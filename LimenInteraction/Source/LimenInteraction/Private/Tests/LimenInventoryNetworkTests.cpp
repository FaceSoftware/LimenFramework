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

class FInventoryTransportCommand : public IAutomationLatentCommand
{
public:
	FInventoryTransportCommand(FAutomationTestBase* InTest, bool bInServer)
		: Test(InTest), bServer(bInServer), Deadline(FPlatformTime::Seconds() + 100.0)
	{
	}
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
		}
	}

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
	FAutomationTestBase* Test;
	bool bServer;
	double Deadline;
	int32 LastStage = 0;
	TWeakObjectPtr<ALimenNetworkTestInventory> Inventory;
	TArray<TWeakObjectPtr<ALimenNetworkTestPeer>> Peers;
	int32 StableFrames = 0;
	double FinishTime = 0.0;
	int32 FirstObservedStage = 0;
	int32 SourceAdded = 0;
	int32 SourceRemoved = 0;
	int32 DestinationAdded = 0;
	int32 DestinationRemoved = 0;
	int32 SlotUpdates = 0;
	int32 SlotsCreated = 0;
	int32 SlotsRemoved = 0;
	FDelegateHandle SourceAddedHandle;
	FDelegateHandle SourceRemovedHandle;
	FDelegateHandle DestinationAddedHandle;
	FDelegateHandle DestinationRemovedHandle;
	FDelegateHandle SlotUpdatedHandle;
	FDelegateHandle SlotCreatedHandle;
	FDelegateHandle SlotRemovedHandle;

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
		if (Stage != LastStage) { StableFrames = 0; LastStage = Stage; }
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
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenInventoryTransportServerTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(FInventoryTransportCommand(this, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryTransportClientTest, "LimenIntegration.Network.Inventory.Client",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenInventoryTransportClientTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(FInventoryTransportCommand(this, false));
	return true;
}

#endif