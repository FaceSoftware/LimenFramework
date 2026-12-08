// Copyright Face Software. All Rights Reserved.

#include "Tests/LimenInventoryNetworkTestTypes.h"

#include "Engine/Engine.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"

ALimenNetworkTestItem::ALimenNetworkTestItem()
{
	bReplicates = true;
	bAlwaysRelevant = true;
}

ALimenNetworkTestInventory::ALimenNetworkTestInventory()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	Source = CreateDefaultSubobject<ULimenInventoryComponent>(TEXT("Source"));
	Destination = CreateDefaultSubobject<ULimenInventoryComponent>(TEXT("Destination"));
	Slots = CreateDefaultSubobject<ULimenSlotInventoryComponent>(TEXT("Slots"));
	Slots->FindOrAddSlot(TEXT("Left")).AllowedClasses.Add(ALimenNetworkTestSlotItem::StaticClass());
	Slots->FindOrAddSlot(TEXT("Right")).AllowedClasses.Add(ALimenNetworkTestDerivedSlotItem::StaticClass());
}

void ALimenNetworkTestInventory::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, First);
	DOREPLIFETIME(ThisClass, Second);
	DOREPLIFETIME(ThisClass, Stage);
}

ALimenNetworkTestPeer::ALimenNetworkTestPeer()
{
	bReplicates = true;
	bOnlyRelevantToOwner = true;
}

void ALimenNetworkTestPeer::ServerAcknowledge_Implementation(int32 Stage)
{
	AcknowledgedStage = FMath::Max(AcknowledgedStage, Stage);
}

#if WITH_DEV_AUTOMATION_TESTS

#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{

/** Finds the active game world matching the requested server or client role. */
UWorld* FindNetworkWorld(bool bServer)
{
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		UWorld* World = Context.World();
		if (World && World->IsGameWorld() && World->HasBegunPlay() && World->GetNetDriver() &&
			(bServer ? World->GetNetMode() == NM_DedicatedServer || World->GetNetMode() == NM_ListenServer : World->GetNetMode() == NM_Client))
		{
			return World;
		}
	}
	return nullptr;
}

/** Drives one side of the replicated inventory transport automation scenario. */
class FInventoryTransportCommand : public IAutomationLatentCommand
{
public:
	/** Initializes a transport participant and its timeout. */
	FInventoryTransportCommand(FAutomationTestBase* InTest, bool bInServer)
		: Test(InTest), bServer(bInServer), Deadline(FPlatformTime::Seconds() + 100.0)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("LimenReconnectRecovery"))) { Deadline += 200.0; }
	}
	/** Unbinds callbacks and destroys server-owned test actors. */
	virtual ~FInventoryTransportCommand() override
	{
		if (Inventory.IsValid())
		{
			Inventory->Source->OnItemAdded.Remove(SourceAddedHandle);
			Inventory->Source->OnItemRemoved.Remove(SourceRemovedHandle);
			Inventory->Destination->OnItemAdded.Remove(DestinationAddedHandle);
			Inventory->Destination->OnItemRemoved.Remove(DestinationRemovedHandle);
			Inventory->Slots->OnSlotItemUpdated.Remove(SlotUpdatedHandle);
			Inventory->Slots->OnSlotCreated.Remove(SlotCreatedHandle);
			Inventory->Slots->OnSlotRemoved.Remove(SlotRemovedHandle);
			if (bServer)
			{
				for (auto& Peer : Peers) { if (Peer.IsValid()) { Peer->Destroy(); } }
				if (IsValid(Inventory->First)) { Inventory->First->Destroy(); }
				if (IsValid(Inventory->Second)) { Inventory->Second->Destroy(); }
				Inventory->Destroy();
			}
		}
	}

	/** Advances the transport scenario until completion or timeout. */
	virtual bool Update() override
	{
		if (FPlatformTime::Seconds() > Deadline)
		{
			Test->AddError(FString::Printf(TEXT("Inventory transport timed out (%s, stage %d). Start a server and two client processes; see LimenInteraction/Tests.md."),
				bServer ? TEXT("server") : TEXT("client"), LastStage));
			return true;
		}
		UWorld* World = FindNetworkWorld(bServer);
		if (!World) { return false; }
		return bServer ? UpdateServer(World) : UpdateClient(World);
	}

private:
	/** Automation test receiving assertions and diagnostics. */
	FAutomationTestBase* Test;
	/** Whether this command is driving the authoritative server. */
	bool bServer;
	/** Absolute deadline for the scenario. */
	double Deadline;
	/** Most recent replicated transport stage. */
	int32 LastStage = 0;
	/** Replicated inventory actor under test. */
	TWeakObjectPtr<ALimenNetworkTestInventory> Inventory;
	/** Owner-relevant peers participating in the scenario. */
	TArray<TWeakObjectPtr<ALimenNetworkTestPeer>> Peers;
	/** Consecutive stable frames used to settle replication state. */
	int32 StableFrames = 0;
	/** Time at which the scenario may finish after its final stage. */
	double FinishTime = 0.0;
	/** First stage observed by this client. */
	int32 FirstObservedStage = 0;
	/** Number of source inventory additions observed. */
	int32 SourceAdded = 0;
	/** Number of source inventory removals observed. */
	int32 SourceRemoved = 0;
	/** Number of destination inventory additions observed. */
	int32 DestinationAdded = 0;
	/** Number of destination inventory removals observed. */
	int32 DestinationRemoved = 0;
	/** Number of slot item updates observed. */
	int32 SlotUpdates = 0;
	/** Number of replicated slot creations observed. */
	int32 SlotsCreated = 0;
	/** Number of replicated slot removals observed. */
	int32 SlotsRemoved = 0;
	/** Whether reconnect recovery has been announced. */
	bool bRecoveryAnnounced = false;
	/** Whether the selected recovery connection has disconnected. */
	bool bObservedDisconnect = false;
	/** Connection selected for reconnect recovery. */
	TWeakObjectPtr<UNetConnection> RecoveryConnection;
	/** Peer that must remain connected during recovery. */
	TWeakObjectPtr<ALimenNetworkTestPeer> InitialPeer;
	/** Handle for the source-add callback. */
	FDelegateHandle SourceAddedHandle;
	/** Handle for the source-remove callback. */
	FDelegateHandle SourceRemovedHandle;
	/** Handle for the destination-add callback. */
	FDelegateHandle DestinationAddedHandle;
	/** Handle for the destination-remove callback. */
	FDelegateHandle DestinationRemovedHandle;
	/** Handle for the slot-update callback. */
	FDelegateHandle SlotUpdatedHandle;
	/** Handle for the slot-created callback. */
	FDelegateHandle SlotCreatedHandle;
	/** Handle for the slot-removed callback. */
	FDelegateHandle SlotRemovedHandle;

	/** Advances authoritative inventory state and handles peer synchronization. */
	bool UpdateServer(UWorld* World)
	{
		if (!Inventory.IsValid())
		{
			Inventory = World->SpawnActor<ALimenNetworkTestInventory>();
			if (!Test->TestTrue(TEXT("Spawn replicated inventory"), Inventory.IsValid())) { return true; }
			Inventory->First = World->SpawnActor<ALimenNetworkTestDerivedSlotItem>();
			Inventory->Second = World->SpawnActor<ALimenNetworkTestDerivedSlotItem>();
			if (!Test->TestNotNull(TEXT("First server item"), Inventory->First.Get()) ||
				!Test->TestNotNull(TEXT("Second server item"), Inventory->Second.Get())) { return true; }
			Test->TestTrue(TEXT("Add first server item"), Inventory->Source->AddItem(Inventory->First.Get()));
			Test->TestTrue(TEXT("Add second server item"), Inventory->Source->AddItem(Inventory->Second.Get()));
			Test->TestTrue(TEXT("Equip first server item"), Inventory->Slots->AddItem(TEXT("Left"), Inventory->First.Get()));
			Inventory->Stage = 1;
		}
		if (bRecoveryAnnounced && Inventory->Stage == 4)
		{
			Peers.RemoveAll([World](const auto& Peer)
			{
				if (!Peer.IsValid()) { return true; }
				const bool bConnected = World->GetNetDriver()->ClientConnections.ContainsByPredicate([&Peer](const UNetConnection* Connection)
				{
					return Connection && Connection->PlayerController && Connection->PlayerController.Get() == Peer->GetOwner();
				});
				if (!bConnected) { Peer->Destroy(); }
				return !bConnected;
			});
		}
		if (bRecoveryAnnounced && !bObservedDisconnect &&
			!World->GetNetDriver()->ClientConnections.Contains(RecoveryConnection.Get()))
		{
			if (!Test->TestTrue(TEXT("Only the selected late peer departed; initial peer remains connected"),
				Peers.Num() == 1 && InitialPeer.IsValid() && Peers[0] == InitialPeer)) { return true; }
			bObservedDisconnect = true;
			Test->AddInfo(TEXT("LIMEN_NETWORK_DISCONNECTED"));
			UE_LOG(LogTemp, Display, TEXT("LIMEN_NETWORK_DISCONNECTED"));
		}
		for (UNetConnection* Connection : World->GetNetDriver()->ClientConnections)
		{
			APlayerController* Controller = Connection ? Connection->PlayerController.Get() : nullptr;
			if (!Controller) { continue; }
			const bool bHasPeer = Peers.ContainsByPredicate([Controller](const auto& Peer)
			{
				return Peer.IsValid() && Peer->GetOwner() == Controller;
			});
			if (!bHasPeer)
			{
				FActorSpawnParameters Params;
				Params.Owner = Controller;
				Peers.Add(World->SpawnActor<ALimenNetworkTestPeer>(Params));
			}
		}
		LastStage = Inventory->Stage;
		const int32 RequiredPeers = LastStage >= 4 ? 2 : 1;
		if (Peers.Num() < RequiredPeers) { return false; }
		for (const auto& Peer : Peers)
		{
			if (!Peer.IsValid() || Peer->AcknowledgedStage < LastStage) { return false; }
		}
		if (LastStage == 4 && FParse::Param(FCommandLine::Get(), TEXT("LimenReconnectRecovery")))
		{
			if (!bRecoveryAnnounced)
			{
				if (!Test->TestEqual(TEXT("Recovery selects exactly two acknowledged peers"), Peers.Num(), 2)) { return true; }
				InitialPeer = Peers[0];
				APlayerController* LateController = Cast<APlayerController>(Peers[1]->GetOwner());
				RecoveryConnection = LateController ? LateController->GetNetConnection() : nullptr;
				if (!Test->TestTrue(TEXT("Recovery selects a real late-client connection"), RecoveryConnection.IsValid())) { return true; }
				Test->AddInfo(TEXT("LIMEN_NETWORK_READY_FOR_DISCONNECT"));
				UE_LOG(LogTemp, Display, TEXT("LIMEN_NETWORK_READY_FOR_DISCONNECT"));
				bRecoveryAnnounced = true;
				Deadline = FPlatformTime::Seconds() + 180.0;
				if (FParse::Param(FCommandLine::Get(), TEXT("LimenDepartForRecovery")))
				{
					Test->AddInfo(FString::Printf(TEXT("Orderly recovery departure after stage-4 RPC acknowledgement: %s"), *RecoveryConnection->Describe()));
					UE_LOG(LogTemp, Display, TEXT("LIMEN_NETWORK_DEPARTING_PEER: %s"), *RecoveryConnection->Describe());
					RecoveryConnection->Close(ENetCloseResult::Cleanup);
				}
			}
			if (!bObservedDisconnect) { return false; }
			Test->TestEqual(TEXT("Reconnect restored two live acknowledged peers"), Peers.Num(), 2);
		}
		switch (LastStage)
		{
		case 1:
			Test->TestTrue(TEXT("Transfer removes exact item from source"), Inventory->Source->GetItem(Inventory->First.Get()));
			Test->TestTrue(TEXT("Transfer adds item to destination"), Inventory->Destination->AddItem(Inventory->First.Get()));
			Test->TestTrue(TEXT("Unequip first item from left"), Inventory->Slots->GetItem(Inventory->First.Get()));
			Test->TestTrue(TEXT("Move equipment to right"), Inventory->Slots->AddItem(TEXT("Right"), Inventory->First.Get()));
			Inventory->Slots->DynamicAddSlot(TEXT("Extra"));
			break;
		case 2:
			Test->TestTrue(TEXT("Remove remaining source item"), Inventory->Source->GetItem(Inventory->Second.Get()));
			Inventory->Slots->DynamicRemoveSlot(TEXT("Extra"));
			break;
		case 3:
			Test->TestTrue(TEXT("Re-add removed item"), Inventory->Source->AddItem(Inventory->Second.Get()));
			Test->TestTrue(TEXT("Equip re-added second item"), Inventory->Slots->AddItem(TEXT("Left"), Inventory->Second.Get()));
			Test->AddInfo(TEXT("LIMEN_NETWORK_READY_FOR_LATE_JOIN"));
			UE_LOG(LogTemp, Display, TEXT("LIMEN_NETWORK_READY_FOR_LATE_JOIN"));
			break;
		case 4:
			Test->TestEqual(TEXT("Two real connections validated the re-added state"), Peers.Num(), 2);
			Test->TestTrue(TEXT("Remove re-added item"), Inventory->Source->GetItem(Inventory->Second.Get()));
			Test->TestTrue(TEXT("Remove transferred item"), Inventory->Destination->GetItem(Inventory->First.Get()));
			Test->TestTrue(TEXT("Unequip second item"), Inventory->Slots->GetItem(Inventory->Second.Get()));
			Test->TestTrue(TEXT("Unequip first item"), Inventory->Slots->GetItem(Inventory->First.Get()));
			break;
		case 5:
			Inventory->First->Destroy();
			Inventory->Second->Destroy();
			break;
		case 6:
			if (FinishTime == 0.0) { FinishTime = FPlatformTime::Seconds() + 4.0; }
			return FPlatformTime::Seconds() >= FinishTime;
		default:
			Test->AddError(TEXT("Unexpected transport stage"));
			return true;
		}
		++Inventory->Stage;
		Inventory->ForceNetUpdate();
		return false;
	}

	/** Validates replicated inventory state and acknowledges it to the server. */
	bool UpdateClient(UWorld* World)
	{
		ALimenNetworkTestPeer* LocalPeer = nullptr;
		for (TActorIterator<ALimenNetworkTestPeer> It(World); It; ++It)
		{
			const APlayerController* Owner = Cast<APlayerController>(It->GetOwner());
			if (Owner && Owner->IsLocalController()) { LocalPeer = *It; break; }
		}
		if (!LocalPeer) { return false; }
		for (TActorIterator<ALimenNetworkTestInventory> It(World); It; ++It) { Inventory = *It; break; }
		if (!Inventory.IsValid() || Inventory->Stage == 0) { return false; }
		const int32 Stage = Inventory->Stage;
		if (LastStage == 0)
		{
			Test->TestEqual(TEXT("Late join observes a persisted snapshot; first client observes initial stage"), Stage,
				FParse::Param(FCommandLine::Get(), TEXT("LimenLateJoin")) ? 4 : 1);
		}
		if (Stage != LastStage)
		{
			StableFrames = 0;
			LastStage = Stage;
			if (Stage == 4 && FParse::Param(FCommandLine::Get(), TEXT("LimenReconnectRecovery")))
			{
				Deadline = FPlatformTime::Seconds() + 180.0;
			}
		}
		const int32 SourceCount = Stage == 1 ? 2 : Stage == 2 || Stage == 4 ? 1 : 0;
		const int32 DestinationCount = Stage >= 2 && Stage <= 4 ? 1 : 0;
		if (Inventory->Source->PeekItems().Num() != SourceCount || Inventory->Destination->PeekItems().Num() != DestinationCount)
		{
			StableFrames = 0;
			return false;
		}
		if (Stage < 6 && (!Inventory->First || !Inventory->Second)) { return false; }
		if (Stage == 6 && (IsValid(Inventory->First) || IsValid(Inventory->Second))) { return false; }
		if (!Inventory->Slots->DoesSlotExist(TEXT("Left")) || !Inventory->Slots->DoesSlotExist(TEXT("Right")) ||
			Inventory->Slots->DoesSlotExist(TEXT("Extra")) != (Stage == 2)) { return false; }
		UObject* ExpectedLeft = Stage == 1 ? Inventory->First.Get() : Stage == 4 ? Inventory->Second.Get() : nullptr;
		UObject* ExpectedRight = Stage >= 2 && Stage <= 4 ? Inventory->First.Get() : nullptr;
		if (Inventory->Slots->PeekItemFromSlot(TEXT("Left")).GetObject() != ExpectedLeft ||
			Inventory->Slots->PeekItemFromSlot(TEXT("Right")).GetObject() != ExpectedRight) { return false; }
		if (++StableFrames < 5) { return false; }
		if (FirstObservedStage == 0)
		{
			FirstObservedStage = Stage;
			SourceAddedHandle = Inventory->Source->OnItemAdded.AddLambda([this](const auto& Item)
			{
				++SourceAdded;
				Test->TestTrue(TEXT("Replicated re-add reports second item identity"), Item.GetObject() == Inventory->Second);
			});
			SourceRemovedHandle = Inventory->Source->OnItemRemoved.AddLambda([this](const auto& Item)
			{
				++SourceRemoved;
				Test->TestTrue(TEXT("Replicated source removal has a known identity"), Item.GetObject() == Inventory->First || Item.GetObject() == Inventory->Second);
			});
			DestinationAddedHandle = Inventory->Destination->OnItemAdded.AddLambda([this](const auto& Item)
			{
				++DestinationAdded;
				Test->TestTrue(TEXT("Replicated transfer reports first item identity"), Item.GetObject() == Inventory->First);
			});
			DestinationRemovedHandle = Inventory->Destination->OnItemRemoved.AddLambda([this](const auto& Item)
			{
				++DestinationRemoved;
				Test->TestTrue(TEXT("Replicated destination removal reports first item identity"), Item.GetObject() == Inventory->First);
			});
			SlotUpdatedHandle = Inventory->Slots->OnSlotItemUpdated.AddLambda([this](const FName&, const auto& Item)
			{
				++SlotUpdates;
				Test->TestTrue(TEXT("Replicated equipment callback preserves item identity"), !Item || Item.GetObject() == Inventory->First || Item.GetObject() == Inventory->Second);
			});
			SlotCreatedHandle = Inventory->Slots->OnSlotCreated.AddLambda([this](const FName& Name, const auto&)
			{
				++SlotsCreated;
				Test->TestEqual(TEXT("Replicated dynamic slot identity"), Name, FName(TEXT("Extra")));
			});
			SlotRemovedHandle = Inventory->Slots->OnSlotRemoved.AddLambda([this](const FName& Name, const auto&)
			{
				++SlotsRemoved;
				Test->TestEqual(TEXT("Replicated removed slot identity"), Name, FName(TEXT("Extra")));
			});
		}
		const bool bLateJoin = FirstObservedStage == 4;
		Test->TestEqual(TEXT("Replicated re-add callback occurs exactly once"), SourceAdded, !bLateJoin && Stage >= 4 ? 1 : 0);
		const int32 ExpectedRemovals = bLateJoin ? int32(Stage >= 5) : Stage >= 5 ? 3 : Stage >= 3 ? 2 : Stage >= 2 ? 1 : 0;
		Test->TestEqual(TEXT("Replicated source removals occur exactly once per operation"), SourceRemoved, ExpectedRemovals);
		Test->TestEqual(TEXT("Replicated transfer addition occurs exactly once"), DestinationAdded, !bLateJoin && Stage >= 2 ? 1 : 0);
		Test->TestEqual(TEXT("Replicated destination removal occurs exactly once"), DestinationRemoved, Stage >= 5 ? 1 : 0);
		const int32 ExpectedSlotUpdates = bLateJoin ? (Stage >= 5 ? 2 : 0) : Stage >= 5 ? 5 : Stage >= 4 ? 3 : Stage >= 2 ? 2 : 0;
		Test->TestEqual(TEXT("Replicated equipment changes notify exactly once"), SlotUpdates, ExpectedSlotUpdates);
		Test->TestEqual(TEXT("Dynamic slot creates once over transport"), SlotsCreated, !bLateJoin && Stage >= 2 ? 1 : 0);
		Test->TestEqual(TEXT("Dynamic slot removes once over transport"), SlotsRemoved, !bLateJoin && Stage >= 3 ? 1 : 0);
		if (Stage <= 4)
		{
			Test->TestEqual(TEXT("First item has exactly one authoritative location"),
				int32(Inventory->Source->ContainsItem(Inventory->First.Get())) + int32(Inventory->Destination->ContainsItem(Inventory->First.Get())), 1);
			Test->TestEqual(TEXT("Source contains the correct second item"), Inventory->Source->ContainsItem(Inventory->Second.Get()), Stage != 3);
			Test->TestFalse(TEXT("Destination never contains second item"), Inventory->Destination->ContainsItem(Inventory->Second.Get()));
		}
		LocalPeer->ServerAcknowledge(Stage);
		if (Stage != 6) { return false; }
		if (FinishTime == 0.0) { FinishTime = FPlatformTime::Seconds() + 1.0; }
		return FPlatformTime::Seconds() >= FinishTime;
	}
};

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryTransportServerTest, "LimenIntegration.Network.Inventory.Server",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs the authoritative side of the replicated inventory transport scenario. */
bool FLimenInventoryTransportServerTest::RunTest(const FString& Parameters)
{
	if (FParse::Param(FCommandLine::Get(), TEXT("LimenDepartForRecovery")) &&
		!FParse::Param(FCommandLine::Get(), TEXT("LimenReconnectRecovery")))
	{
		AddError(TEXT("LimenDepartForRecovery requires LimenReconnectRecovery on the server"));
		return false;
	}
	ADD_LATENT_AUTOMATION_COMMAND(FInventoryTransportCommand(this, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryTransportClientTest, "LimenIntegration.Network.Inventory.Client",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs a client participant in the replicated inventory transport scenario. */
bool FLimenInventoryTransportClientTest::RunTest(const FString& Parameters)
{
	if (FParse::Param(FCommandLine::Get(), TEXT("LimenDepartForRecovery")))
	{
		AddError(TEXT("LimenDepartForRecovery is server-only; clients use LimenReconnectRecovery and late clients also use LimenLateJoin"));
		return false;
	}
	ADD_LATENT_AUTOMATION_COMMAND(FInventoryTransportCommand(this, false));
	return true;
}

namespace
{
/** Runs repeated inventory load, transfer, and drain rounds over the network. */
class FInventoryLoadCommand : public IAutomationLatentCommand
{
public:
	/** Initializes a load-test participant and selects performance or stress mode. */
	FInventoryLoadCommand(FAutomationTestBase* InTest, bool bInServer, bool bInStress)
		: Test(InTest), bServer(bInServer), bStress(bInStress), Deadline(FPlatformTime::Seconds() + 300.0) {}
	/** Unbinds callbacks and destroys server-owned test actors and items. */
	virtual ~FInventoryLoadCommand() override
	{
		if (Inventory.IsValid())
		{
			Inventory->Source->OnItemAdded.Remove(SourceAdd);
			Inventory->Source->OnItemRemoved.Remove(SourceRemove);
			Inventory->Destination->OnItemAdded.Remove(DestinationAdd);
			Inventory->Destination->OnItemRemoved.Remove(DestinationRemove);
			Inventory->Slots->OnSlotItemUpdated.Remove(SlotUpdate);
			if (bServer)
			{
				for (auto& Peer : Peers) { if (Peer.IsValid()) { Peer->Destroy(); } }
				for (auto& Item : Items) { if (Item.IsValid()) { Item->Destroy(); } }
				Inventory->Destroy();
			}
		}
	}
	/** Advances a load-test round until completion or watchdog timeout. */
	virtual bool Update() override
	{
		if (FPlatformTime::Seconds() > Deadline) { Test->AddError(TEXT("Inventory load watchdog: requires server and two clients running matching tests")); return true; }
		UWorld* World = FindNetworkWorld(bServer);
		if (!World) { return false; }
		return bServer ? Server(World) : Client(World);
	}
private:
	/** Returns the number of load rounds for the selected mode. */
	int32 Rounds() const { return bStress ? 64 : 3; }
	/** Returns the item count for a load round. */
	int32 Count(int32 Round) const { return bStress ? 8 : 16 << (Round * 2); }
	/** Totals outgoing bytes across active client connections. */
	uint64 SentBytes(UWorld* World) const
	{
		uint64 Total = 0;
		for (const UNetConnection* Connection : World->GetNetDriver()->ClientConnections)
		{
			if (Connection) { Total += static_cast<uint32>(Connection->OutTotalBytes); }
		}
		return Total;
	}
	/** Performs the server side of the current load-test phase. */
	bool Server(UWorld* World)
	{
		if (!Inventory.IsValid())
		{
			int32 ConnectedPlayers = 0;
			for (const UNetConnection* Connection : World->GetNetDriver()->ClientConnections)
			{
				if (Connection && Connection->PlayerController) { ++ConnectedPlayers; }
			}
			if (ConnectedPlayers < 2) { return false; }
			if (ConnectedPlayers > 2) { Test->AddError(TEXT("Inventory load tests require exactly two clients")); return true; }
			Inventory = World->SpawnActor<ALimenNetworkTestInventory>();
			if (!Test->TestTrue(TEXT("Load inventory spawned"), Inventory.IsValid())) { return true; }
			Inventory->Stage = 1;
			for (UNetConnection* Connection : World->GetNetDriver()->ClientConnections)
			{
				if (!Connection || !Connection->PlayerController) { continue; }
				FActorSpawnParameters Params;
				Params.Owner = Connection->PlayerController.Get();
				Peers.Add(World->SpawnActor<ALimenNetworkTestPeer>(Params));
			}
			if (Peers.Num() != 2) { Test->AddError(TEXT("Connect exactly two clients before starting load tests")); return true; }
		}
		for (auto& Peer : Peers) { if (!Peer.IsValid() || Peer->AcknowledgedStage < Inventory->Stage) { return false; } }
		const int32 Stage = Inventory->Stage;
		if (Stage > 1 && LastMeasuredStage != Stage)
		{
			LastMeasuredStage = Stage;
			const int32 Round = (Stage - 2) / 4;
			Test->AddInfo(FString::Printf(TEXT("InventoryTransport mode=%s round=%d items=%d stage=%d ack_ms=%.3f connections_out_bytes_delta=%llu"),
				bStress ? TEXT("stress") : TEXT("performance"), Round, Count(Round), Stage,
				(FPlatformTime::Seconds() - StageStart) * 1000, SentBytes(World) - BytesStart));
		}
		if (Stage == 1 + Rounds() * 4)
		{
			if (!FinishTime) { FinishTime = FPlatformTime::Seconds() + 2.0; }
			return FPlatformTime::Seconds() >= FinishTime;
		}
		const int32 Next = Stage + 1;
		const int32 Round = (Next - 2) / 4;
		const int32 Phase = (Next - 2) % 4;
		StageStart = FPlatformTime::Seconds();
		BytesStart = SentBytes(World);
		if (Phase == 0)
		{
			Items.Reset();
			for (int32 Index = 0; Index < Count(Round); ++Index)
			{
				auto* Item = World->SpawnActor<ALimenNetworkTestDerivedSlotItem>();
				if (!Test->TestNotNull(TEXT("Load item spawned"), Item)) { return true; }
				Items.Add(Item);
				Test->TestTrue(TEXT("Load item inserted once"), Inventory->Source->AddItem(Item));
				Test->TestFalse(TEXT("Duplicate insertion rejected"), Inventory->Source->AddItem(Item));
			}
			Inventory->First = Items[0].Get();
		}
		else if (Phase == 1)
		{
			for (auto& Item : Items)
			{
				Test->TestTrue(TEXT("Transfer removes exact source identity"), Inventory->Source->GetItem(Item.Get()));
				Test->TestTrue(TEXT("Transfer inserts exact destination identity"), Inventory->Destination->AddItem(Item.Get()));
			}
			Test->TestTrue(TEXT("Equip transferred identity"), Inventory->Slots->AddItem(TEXT("Left"), Inventory->First.Get()));
		}
		else if (Phase == 2)
		{
			Test->TestTrue(TEXT("Unequip before draining"), Inventory->Slots->GetItem(Inventory->First.Get()));
			for (auto& Item : Items)
			{
				Test->TestTrue(TEXT("Drain destination identity"), Inventory->Destination->GetItem(Item.Get()));
				Test->TestFalse(TEXT("Repeated removal is silent"), Inventory->Destination->GetItem(Item.Get()));
			}
		}
		else { for (auto& Item : Items) { if (Item.IsValid()) { Item->Destroy(); } } Inventory->First = nullptr; }
		Inventory->Stage = Next;
		Inventory->ForceNetUpdate();
		return false;
	}
	/** Validates client state and acknowledges each stable phase. */
	bool Client(UWorld* World)
	{
		ALimenNetworkTestPeer* LocalPeer = nullptr;
		for (TActorIterator<ALimenNetworkTestPeer> It(World); It; ++It)
		{
			auto* Owner = Cast<APlayerController>(It->GetOwner());
			if (Owner && Owner->IsLocalController()) { LocalPeer = *It; break; }
		}
		if (!LocalPeer) { return false; }
		if (!Inventory.IsValid())
		{
			for (TActorIterator<ALimenNetworkTestInventory> It(World); It; ++It) { Inventory = *It; break; }
			if (!Inventory.IsValid()) { return false; }
			Test->TestTrue(TEXT("Client subscribes before load begins"), Inventory->Stage <= 1);
			SourceAdd = Inventory->Source->OnItemAdded.AddLambda([this](const auto& Item) { ++SourceAdded; Test->TestTrue(TEXT("Source callback has identity"), IsValid(Item.GetObject())); });
			SourceRemove = Inventory->Source->OnItemRemoved.AddLambda([this](const auto& Item) { ++SourceRemoved; Test->TestTrue(TEXT("Source removal has identity"), RoundIdentities.Contains(Item.GetObject())); });
			DestinationAdd = Inventory->Destination->OnItemAdded.AddLambda([this](const auto& Item) { ++DestinationAdded; Test->TestTrue(TEXT("Transfer callback conserves identity"), RoundIdentities.Contains(Item.GetObject())); });
			DestinationRemove = Inventory->Destination->OnItemRemoved.AddLambda([this](const auto& Item) { ++DestinationRemoved; Test->TestTrue(TEXT("Drain callback conserves identity"), RoundIdentities.Contains(Item.GetObject())); });
			SlotUpdate = Inventory->Slots->OnSlotItemUpdated.AddLambda([this](const FName&, const auto& Item) { ++SlotUpdates; Test->TestTrue(TEXT("Equipment callback conserves identity"), !Item || RoundIdentities.Contains(Item.GetObject())); });
		}
		const int32 Stage = Inventory->Stage;
		if (Stage < 1) { return false; }
		const int32 Round = Stage == 1 ? 0 : (Stage - 2) / 4;
		const int32 Phase = Stage == 1 ? 3 : (Stage - 2) % 4;
		const auto Source = Inventory->Source->PeekItems();
		const auto Destination = Inventory->Destination->PeekItems();
		if (Source.Num() != (Phase == 0 ? Count(Round) : 0) || Destination.Num() != (Phase == 1 ? Count(Round) : 0)) { StableFrames = 0; return false; }
		if ((Phase == 1 ? Inventory->First.Get() : nullptr) != Inventory->Slots->PeekItemFromSlot(TEXT("Left")).GetObject()) { StableFrames = 0; return false; }
		if (Phase == 3)
		{
			if (IsValid(Inventory->First)) { return false; }
			for (const auto& Item : ClientItems) { if (Item.IsValid()) { return false; } }
		}
		if (LastStage != Stage) { LastStage = Stage; StableFrames = 0; }
		if (++StableFrames < 5) { return false; }
		if (Phase == 0)
		{
			RoundIdentities.Reset();
			ClientItems.Reset();
			for (const auto& Item : Source)
			{
				Test->TestTrue(TEXT("Source contains unique live identities"), IsValid(Item.GetObject()) && !RoundIdentities.Contains(Item.GetObject()));
				RoundIdentities.Add(Item.GetObject());
				ClientItems.Add(Item->GetActor());
			}
		}
		if (Phase == 1)
		{
			for (const auto& Item : Destination) { Test->TestTrue(TEXT("Destination contains original identities"), RoundIdentities.Contains(Item.GetObject())); }
		}
		int32 Previous = 0;
		for (int32 Index = 0; Index < Round; ++Index) { Previous += Count(Index); }
		const int32 Current = Stage == 1 ? 0 : Count(Round);
		Test->TestEqual(TEXT("No duplicate source add callbacks"), SourceAdded, Previous + Current);
		Test->TestEqual(TEXT("No duplicate source remove callbacks"), SourceRemoved, Previous + (Phase >= 1 ? Current : 0));
		Test->TestEqual(TEXT("No duplicate transfer callbacks"), DestinationAdded, Previous + (Phase >= 1 ? Current : 0));
		Test->TestEqual(TEXT("No duplicate drain callbacks"), DestinationRemoved, Previous + (Phase >= 2 ? Current : 0));
		Test->TestEqual(TEXT("No duplicate equip callbacks"), SlotUpdates, Round * 2 + (Stage == 1 || Phase == 0 ? 0 : Phase == 1 ? 1 : 2));
		if (LastAcknowledgedStage != Stage) { LocalPeer->ServerAcknowledge(Stage); LastAcknowledgedStage = Stage; }
		if (Stage != 1 + Rounds() * 4) { return false; }
		if (!FinishTime) { FinishTime = FPlatformTime::Seconds() + 1.0; }
		return FPlatformTime::Seconds() >= FinishTime;
	}
	/** Automation test receiving assertions and diagnostics. */
	FAutomationTestBase* Test;
	/** Whether this command is driving the authoritative server. */
	bool bServer;
	/** Whether the high-volume stress profile is selected. */
	bool bStress;
	/** Absolute deadline for the load test. */
	double Deadline;
	/** Start time of the current stage measurement. */
	double StageStart = 0;
	/** Earliest completion time after the last stage. */
	double FinishTime = 0;
	/** Outgoing byte total at the start of the current stage. */
	uint64 BytesStart = 0;
	/** Replicated inventory actor under test. */
	TWeakObjectPtr<ALimenNetworkTestInventory> Inventory;
	/** Owner-relevant peers participating in the load test. */
	TArray<TWeakObjectPtr<ALimenNetworkTestPeer>> Peers;
	/** Items currently created for the server-side load round. */
	TArray<TWeakObjectPtr<ALimenNetworkTestItem>> Items;
	/** Item actors retained by the client for lifetime checks. */
	TArray<TWeakObjectPtr<AActor>> ClientItems;
	/** Item identities expected through the current round's callbacks. */
	TSet<UObject*> RoundIdentities;
	FDelegateHandle SourceAdd; /**< Handle for the source-add callback. */
	FDelegateHandle SourceRemove; /**< Handle for the source-remove callback. */
	FDelegateHandle DestinationAdd; /**< Handle for the destination-add callback. */
	FDelegateHandle DestinationRemove; /**< Handle for the destination-remove callback. */
	FDelegateHandle SlotUpdate; /**< Handle for the slot-update callback. */
	int32 SourceAdded = 0; /**< Number of source additions observed by the client. */
	int32 SourceRemoved = 0; /**< Number of source removals observed by the client. */
	int32 DestinationAdded = 0; /**< Number of destination additions observed by the client. */
	int32 DestinationRemoved = 0; /**< Number of destination removals observed by the client. */
	int32 SlotUpdates = 0; /**< Number of slot updates observed by the client. */
	int32 LastStage = 0; /**< Most recently observed stage. */
	int32 StableFrames = 0; /**< Consecutive stable frames for the current stage. */
	int32 LastAcknowledgedStage = 0; /**< Most recently acknowledged server stage. */
	int32 LastMeasuredStage = 0; /**< Most recently measured server stage. */
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryPerformanceServerTest, "LimenIntegration.Network.Performance.Inventory.Server",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter)
/** Measures server-side inventory replication performance over the network. */
bool FLimenInventoryPerformanceServerTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(FInventoryLoadCommand(this, true, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryPerformanceClientTest, "LimenIntegration.Network.Performance.Inventory.Client",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter)
/** Measures client-side inventory replication performance over the network. */
bool FLimenInventoryPerformanceClientTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(FInventoryLoadCommand(this, false, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryStressServerTest, "LimenIntegration.Network.Stress.Inventory.Server",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::StressFilter)
/** Runs the server side of the high-volume inventory replication stress scenario. */
bool FLimenInventoryStressServerTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(FInventoryLoadCommand(this, true, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryStressClientTest, "LimenIntegration.Network.Stress.Inventory.Client",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::StressFilter)
/** Runs the client side of the high-volume inventory replication stress scenario. */
bool FLimenInventoryStressClientTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(FInventoryLoadCommand(this, false, true));
	return true;
}

#endif