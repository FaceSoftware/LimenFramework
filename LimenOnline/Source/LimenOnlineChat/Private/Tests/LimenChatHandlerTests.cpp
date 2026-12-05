#if WITH_DEV_AUTOMATION_TESTS

#include "Actors/LimenChatHandler.h"

#include "Engine/World.h"
#include "Misc/AutomationTest.h"

namespace LimenChatTests
{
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
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenChatLocalRegistrationTest,
	"Limen.Online.Chat.LocalRegistrationNotifiesListeners",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenChatReplicationNotificationTest,
	"Limen.Online.Chat.ReplicationNotificationHandlesEmptyAndSortedHistory",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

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
	TestEqual(TEXT("Nonempty replication notifies once"), Notifications, 1);
	TestEqual(TEXT("Notification uses latest timestamp, not insertion order"), ReceivedId, Newer.Id);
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

#endif