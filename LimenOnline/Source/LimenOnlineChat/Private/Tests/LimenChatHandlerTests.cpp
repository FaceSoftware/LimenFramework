#if WITH_DEV_AUTOMATION_TESTS

#include "Actors/LimenChatHandler.h"

#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

namespace LimenChatTests
{
	/** @brief Owns a transient world for chat-handler automation tests. */
	struct FTestWorld
	{
		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);

		~FTestWorld()
		{
			if (World)
			{
				World->DestroyWorld(false);
			}
		}
	};

	/** @brief Gets the handler's private replicated container through reflection. */
	static FMessageArrayContainer* GetMessageContainer(ALimenChatHandler* Handler)
	{
		const FStructProperty* Property = FindFProperty<FStructProperty>(ALimenChatHandler::StaticClass(), TEXT("ChatMessages"));
		return Property ? Property->ContainerPtrToValuePtr<FMessageArrayContainer>(Handler) : nullptr;
	}
}

/** @brief Checks local message storage and listener notification. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenChatLocalRegistrationTest,
	"Limen.Online.Chat.LocalRegistrationNotifiesListeners",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenChatLocalRegistrationTest::RunTest(const FString& Parameters)
{
	LimenChatTests::FTestWorld TestWorld;
	if (!TestNotNull(TEXT("Transient world"), TestWorld.World))
	{
		return false;
	}
	ALimenChatHandler* Handler = TestWorld.World->SpawnActor<ALimenChatHandler>();
	if (!TestNotNull(TEXT("Chat handler"), Handler))
	{
		return false;
	}
	TestEqual(TEXT("Offline world uses standalone net mode"), Handler->GetNetMode(), NM_Standalone);
	int32 Notifications = 0;
	FGuid ReceivedId;
	Handler->OnNewChatMessageReceived.AddLambda([&](FChatMessage& Message)
	{
		++Notifications;
		ReceivedId = Message.Id;
	});
	const FChatMessage Message(TEXT("sender"), TEXT("offline message"));
	Handler->RegisterMessage(Message);
	TestEqual(TEXT("Local listeners receive exactly one notification"), Notifications, 1);
	TestEqual(TEXT("Notification carries the registered message"), ReceivedId, Message.Id);
	TArray<FChatMessage> Messages = Handler->GetChatMessages();
	TestEqual(TEXT("Message is stored"), Messages.Num(), 1);
	if (!Messages.IsEmpty())
	{
		TestEqual(TEXT("Sender is preserved"), Messages[0].SenderName, Message.SenderName);
		TestEqual(TEXT("Content is preserved"), Messages[0].MessageContent, Message.MessageContent);
	}
	Messages.Reset();
	TestEqual(TEXT("Returned history is a copy"), Handler->GetChatMessages().Num(), 1);
	Handler->OnNewChatMessageReceived.Clear();
	return true;
}

/** @brief Checks that only replicated additions notify and that history is returned in order. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenChatReplicationNotificationTest,
	"Limen.Online.Chat.ReplicationNotificationHandlesEmptyAndSortedHistory",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenChatReplicationNotificationTest::RunTest(const FString& Parameters)
{
	LimenChatTests::FTestWorld TestWorld;
	if (!TestNotNull(TEXT("Transient world"), TestWorld.World))
	{
		return false;
	}
	ALimenChatHandler* Handler = TestWorld.World->SpawnActor<ALimenChatHandler>();
	if (!TestNotNull(TEXT("Chat handler"), Handler))
	{
		return false;
	}
	UFunction* OnRep = Handler->FindFunction(TEXT("OnRep_ChatMessages"));
	if (!TestNotNull(TEXT("Replication notification function"), OnRep))
	{
		return false;
	}
	FMessageArrayContainer* Container = LimenChatTests::GetMessageContainer(Handler);
	if (!TestNotNull(TEXT("Replicated message container"), Container))
	{
		return false;
	}
	int32 Notifications = 0;
	FGuid ReceivedId;
	Handler->OnNewChatMessageReceived.AddLambda([&](FChatMessage& Message)
	{
		++Notifications;
		ReceivedId = Message.Id;
	});
	// Invoke the native callback without AActor's pre-play world dispatch gate.
	Handler->UObject::ProcessEvent(OnRep, nullptr);
	TestEqual(TEXT("Empty replicated history does not notify"), Notifications, 0);
	FChatMessage Newer(TEXT("newer"), TEXT("second"));
	Newer.Timestamp = FDateTime(2024, 1, 2);
	FChatMessage Older(TEXT("older"), TEXT("first"));
	Older.Timestamp = FDateTime(2024, 1, 1);
	Handler->RegisterMessage(Newer);
	Handler->RegisterMessage(Older);
	Notifications = 0;
	Handler->UObject::ProcessEvent(OnRep, nullptr);
	TestEqual(TEXT("Update without additions does not notify"), Notifications, 0);
	TArray<int32> AddedIndices = {1};
	Container->PostReplicatedAdd(AddedIndices, Container->Items.Num());
	Handler->UObject::ProcessEvent(OnRep, nullptr);
	TestEqual(TEXT("Single addition notifies once"), Notifications, 1);
	TestEqual(TEXT("Older addition is notified instead of the latest message"), ReceivedId, Older.Id);
	Handler->UObject::ProcessEvent(OnRep, nullptr);
	TestEqual(TEXT("Addition is not notified again"), Notifications, 1);
	const TArray<FChatMessage> Messages = Handler->GetChatMessages();
	TestEqual(TEXT("Both messages remain stored"), Messages.Num(), 2);
	if (Messages.Num() == 2)
	{
		TestEqual(TEXT("History is oldest first"), Messages[0].Id, Older.Id);
		TestEqual(TEXT("History is newest last"), Messages[1].Id, Newer.Id);
	}
	Handler->OnNewChatMessageReceived.Clear();
	return true;
}

/** @brief Checks that every message added in one update is notified in timestamp order. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenChatReplicationBatchTest,
	"Limen.Online.Chat.ReplicationNotifiesEveryAddedMessage",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenChatReplicationBatchTest::RunTest(const FString& Parameters)
{
	LimenChatTests::FTestWorld TestWorld;
	if (!TestNotNull(TEXT("Transient world"), TestWorld.World))
	{
		return false;
	}
	ALimenChatHandler* Handler = TestWorld.World->SpawnActor<ALimenChatHandler>();
	if (!TestNotNull(TEXT("Chat handler"), Handler))
	{
		return false;
	}
	UFunction* OnRep = Handler->FindFunction(TEXT("OnRep_ChatMessages"));
	FMessageArrayContainer* Container = LimenChatTests::GetMessageContainer(Handler);
	if (!TestNotNull(TEXT("Replication notification function"), OnRep)
		|| !TestNotNull(TEXT("Replicated message container"), Container))
	{
		return false;
	}
	FChatMessage Existing(TEXT("existing"), TEXT("already notified"));
	Existing.Timestamp = FDateTime(2024, 1, 4);
	FChatMessage Third(TEXT("third"), TEXT("third"));
	Third.Timestamp = FDateTime(2024, 1, 3);
	FChatMessage First(TEXT("first"), TEXT("first"));
	First.Timestamp = FDateTime(2024, 1, 1);
	FChatMessage Second(TEXT("second"), TEXT("second"));
	Second.Timestamp = FDateTime(2024, 1, 2);
	for (const FChatMessage& Message : {Existing, Third, First, Second})
	{
		Handler->RegisterMessage(Message);
	}
	TArray<FGuid> ReceivedIds;
	Handler->OnNewChatMessageReceived.AddLambda([&](FChatMessage& Message) { ReceivedIds.Add(Message.Id); });
	TArray<int32> AddedIndices = {1, 2, 3};
	Container->PostReplicatedAdd(AddedIndices, Container->Items.Num());
	Handler->UObject::ProcessEvent(OnRep, nullptr);
	TestEqual(TEXT("Each added message notifies once"), ReceivedIds.Num(), 3);
	if (ReceivedIds.Num() == 3)
	{
		TestEqual(TEXT("Oldest addition is first"), ReceivedIds[0], First.Id);
		TestEqual(TEXT("Middle addition is second"), ReceivedIds[1], Second.Id);
		TestEqual(TEXT("Newest addition is last"), ReceivedIds[2], Third.Id);
	}
	Handler->OnNewChatMessageReceived.Clear();
	return true;
}

/** @brief Checks handler-level notifications for replicated changes and removals. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenChatReplicationChangeRemoveTest,
	"Limen.Online.Chat.ReplicationNotifiesChangesAndRemovals",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenChatReplicationChangeRemoveTest::RunTest(const FString& Parameters)
{
	LimenChatTests::FTestWorld TestWorld;
	if (!TestNotNull(TEXT("Transient world"), TestWorld.World))
	{
		return false;
	}
	ALimenChatHandler* Handler = TestWorld.World->SpawnActor<ALimenChatHandler>();
	if (!TestNotNull(TEXT("Chat handler"), Handler))
	{
		return false;
	}
	FMessageArrayContainer* Container = LimenChatTests::GetMessageContainer(Handler);
	if (!TestNotNull(TEXT("Replicated message container"), Container))
	{
		return false;
	}
	const FChatMessage Message(TEXT("sender"), TEXT("message"));
	Handler->RegisterMessage(Message);
	TArray<FGuid> ChangedIds;
	TArray<FGuid> RemovedIds;
	Handler->OnChatMessageChanged.AddLambda([&](FChatMessage& Changed) { ChangedIds.Add(Changed.Id); });
	Handler->OnChatMessageRemoved.AddLambda([&](FChatMessage& Removed) { RemovedIds.Add(Removed.Id); });
	TArray<int32> Indices = {0};
	Container->PostReplicatedChange(Indices, Container->Items.Num());
	TestEqual(TEXT("Change notifies once"), ChangedIds.Num(), 1);
	TestTrue(TEXT("Change carries the message"), ChangedIds.Contains(Message.Id));
	TestEqual(TEXT("Change does not notify removal"), RemovedIds.Num(), 0);
	Container->PreReplicatedRemove(Indices, 0);
	TestEqual(TEXT("Removal notifies once"), RemovedIds.Num(), 1);
	TestTrue(TEXT("Removal carries the message"), RemovedIds.Contains(Message.Id));
	Handler->OnChatMessageChanged.Clear();
	Handler->OnChatMessageRemoved.Clear();
	return true;
}

/** @brief Measures registration, history-copy, and batch-notification costs. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenChatScalingTest, "LimenPerformance.Online.Chat.HistoryScaling",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter)

bool FLimenChatScalingTest::RunTest(const FString& Parameters)
{
	for (const int32 Count : {16, 256, 4096})
	{
		LimenChatTests::FTestWorld Fixture;
		auto* Handler = Fixture.World->SpawnActor<ALimenChatHandler>();
		if (!TestNotNull(TEXT("Transient chat handler"), Handler)) { return false; }
		TArray<FChatMessage> Input;
		TSet<FGuid> Identities;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			FChatMessage Message(TEXT("assessment"), FString::ChrN(128, TCHAR('x')));
			Message.Timestamp = FDateTime(2026, 1, 1) + FTimespan::FromSeconds(Count - Index);
			Input.Add(Message);
			Identities.Add(Message.Id);
		}
		int32 Notifications = 0;
		Handler->OnNewChatMessageReceived.AddLambda([&](FChatMessage& Message) { ++Notifications; });
		const double Start = FPlatformTime::Seconds();
		for (const auto& Message : Input) { Handler->RegisterMessage(Message); }
		const double Registered = FPlatformTime::Seconds();
		const auto History = Handler->GetChatMessages();
		const double Copied = FPlatformTime::Seconds();
		TestEqual(TEXT("One notification per input message"), Notifications, Count);
		TestEqual(TEXT("History conserves message count"), History.Num(), Count);
		bool bIdentity = true;
		for (int32 Index = 0; Index < History.Num(); ++Index)
		{
			bIdentity &= Identities.Remove(History[Index].Id) == 1;
		}
		TestTrue(TEXT("History preserves each unique message"), bIdentity && Identities.IsEmpty());
		auto* OnRep = Handler->FindFunction(TEXT("OnRep_ChatMessages"));
		if (!TestNotNull(TEXT("Chat replication callback"), OnRep)) { Handler->OnNewChatMessageReceived.Clear(); return false; }
		FMessageArrayContainer* Container = LimenChatTests::GetMessageContainer(Handler);
		if (!TestNotNull(TEXT("Replicated message container"), Container)) { Handler->OnNewChatMessageReceived.Clear(); return false; }
		TArray<int32> AddedIndices;
		for (int32 Index = 0; Index < Count; ++Index) { AddedIndices.Add(Index); }
		const double NotifyStart = FPlatformTime::Seconds();
		Container->PostReplicatedAdd(AddedIndices, Count);
		Handler->UObject::ProcessEvent(OnRep, nullptr);
		const double End = FPlatformTime::Seconds();
		TestEqual(TEXT("One notification per replicated addition"), Notifications, Count * 2);
		const auto SortedHistory = Handler->GetChatMessages();
		bool bOrdered = true;
		for (int32 Index = 1; Index < SortedHistory.Num(); ++Index)
		{
			bOrdered &= SortedHistory[Index - 1].Timestamp <= SortedHistory[Index].Timestamp;
		}
		TestTrue(TEXT("History is returned oldest first"), bOrdered);
		AddInfo(FString::Printf(TEXT("Chat messages=%d content_chars=128 register_ms=%.3f history_copy_ms=%.3f batch_notify_ms=%.3f history_capacity_bytes=%llu"),
			Count, (Registered - Start) * 1000, (Copied - Registered) * 1000, (End - NotifyStart) * 1000,
			static_cast<uint64>(History.GetAllocatedSize())));
		Handler->OnNewChatMessageReceived.Clear();
	}
	return true;
}

#endif