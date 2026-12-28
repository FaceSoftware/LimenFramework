// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenNotificationRuntimeTestTypes.h"
#include "Components/LimenNotificationComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"

namespace
{
	/**
	 * @brief Test fixture that spins up a minimal game world with a HUD, player controller,
	 * and a registered ULimenNotificationComponent wired to a recorder.
	 */
	struct FNotificationRuntimeWorld
	{
		/** @brief Holds the global frame counter steady while the isolated world runs. */
		TGuardValue<uint64> FrameCounterScope{GFrameCounter, GFrameCounter};
		/** @brief Minimal game world hosting the test actors and notification timers. */
		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
		/** @brief Notification component under test. */
		ULimenNotificationComponent* Component;
		/** @brief Delegate target that records notification broadcasts. */
		ULimenNotificationRuntimeRecorder* Recorder;
		/** @brief Creates and initializes the test world, HUD, controller, component, and recorder. */
		FNotificationRuntimeWorld()
		{
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			FActorSpawnParameters SpawnParameters;
			SpawnParameters.Owner = World->SpawnActor<APlayerController>();
			AHUD* Hud = World->SpawnActor<AHUD>(SpawnParameters);
			Component = NewObject<ULimenNotificationComponent>(Hud);
			Hud->AddInstanceComponent(Component);
			Component->RegisterComponent();
			Hud->DispatchBeginPlay();
			FindFProperty<FIntProperty>(Component->GetClass(), TEXT("MaxConsecutiveNotifications"))->SetPropertyValue_InContainer(Component, 1);
			Recorder = NewObject<ULimenNotificationRuntimeRecorder>(Component);
			Component->OnNewNotification.AddDynamic(Recorder, &ULimenNotificationRuntimeRecorder::Record);
			Advance(0.f);
		}
		/** @brief Ends play and destroys the isolated world and its world context. */
		~FNotificationRuntimeWorld()
		{
			if (Component->HasBegunPlay())
			{
				Component->EndPlay(EEndPlayReason::Destroyed);
			}
			World->DestroyWorld(false);
			GEngine->DestroyWorldContext(World);
		}
		/** @brief Advances the world timer manager by the specified duration. */
		void Advance(float Seconds) { ++GFrameCounter; World->GetTimerManager().Tick(Seconds); }
	};

	/** @brief Builds a notification with the given title and a custom display duration. */
	TSharedRef<const FLimenNotification> Notification(const TCHAR* Title, float Duration = 0.2f)
	{
		FNotificationParams Params;
		Params.NotificationTitle = FText::FromString(Title);
		Params.bUseCustomDisplayTime = true;
		Params.DisplayTime = Duration;
		return MakeShared<FLimenNotification>(Params);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenNotificationQueueTimingTest, "Limen.Core.Notifications.QueueTimingAndDuplicates",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** @brief Verifies notification FIFO ordering, duration timing, and duplicate rejection. */
bool FLimenNotificationQueueTimingTest::RunTest(const FString& Parameters)
{
	FNotificationRuntimeWorld Fixture;
	TestTrue(TEXT("Registered notification component has begun play"), Fixture.Component->HasBegunPlay());
	TestNotNull(TEXT("HUD initialized with its owning controller"), CastChecked<AHUD>(Fixture.Component->GetOwner())->GetOwningPlayerController());
	const auto First = Notification(TEXT("First"));
	TestTrue(TEXT("Notification retains custom duration flag"), First->UseCustomDisplayTime());
	Fixture.Component->QueueNotification(First);
	AddExpectedError(TEXT("Ignoring duplicated notification. In queue: 0"), EAutomationExpectedErrorFlags::Contains, 1);
	Fixture.Component->QueueNotification(First);
	const auto Second = Notification(TEXT("Second"));
	Fixture.Component->QueueNotification(Second);
	AddExpectedError(TEXT("Ignoring duplicated notification. In queue: 1"), EAutomationExpectedErrorFlags::Contains, 1);
	Fixture.Component->QueueNotification(Second);
	Fixture.Component->QueueNotification(Notification(TEXT("Third")));
	TestEqual(TEXT("Only first notification displays immediately"), Fixture.Recorder->Titles.Num(), 1);
	Fixture.Advance(0.1f);
	TestEqual(TEXT("Custom duration has not elapsed"), Fixture.Recorder->Titles.Num(), 1);
	Fixture.Advance(0.11f);
	TestEqual(TEXT("Custom duration releases a queue slot"), Fixture.Recorder->Titles.Num(), 2);
	if (Fixture.Recorder->Titles.Num() >= 2) { TestEqual(TEXT("Pending queue is FIFO"), Fixture.Recorder->Titles[1], FString(TEXT("Second"))); }
	Fixture.Advance(0.21f);
	TestEqual(TEXT("Third notification eventually displays"), Fixture.Recorder->Titles.Num(), 3);
	if (Fixture.Recorder->Titles.Num() >= 3) { TestEqual(TEXT("FIFO tail retained"), Fixture.Recorder->Titles[2], FString(TEXT("Third"))); }
	Fixture.Advance(0.21f);
	Fixture.Component->QueueNotification(First);
	TestEqual(TEXT("Expired notification may be queued again"), Fixture.Recorder->Titles.Num(), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenNotificationTeardownTest, "Limen.Core.Notifications.InvalidDurationAndTeardown",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** @brief Verifies invalid durations fall back safely and teardown releases active work. */
bool FLimenNotificationTeardownTest::RunTest(const FString& Parameters)
{
	FNotificationRuntimeWorld Fixture;
	TestTrue(TEXT("Registered notification component has begun play"), Fixture.Component->HasBegunPlay());
	TestNotNull(TEXT("HUD initialized with its owning controller"), CastChecked<AHUD>(Fixture.Component->GetOwner())->GetOwningPlayerController());
	Fixture.Component->QueueNotification(Notification(TEXT("Invalid"), 0.f));
	Fixture.Component->QueueNotification(Notification(TEXT("AfterInvalid")));
	Fixture.Advance(3.1f);
	TestEqual(TEXT("Zero duration cannot permanently occupy capacity"), Fixture.Recorder->Titles.Num(), 2);
	const auto Pending = Notification(TEXT("Pending"));
	{
		const auto Active = Notification(TEXT("Active"));
		Fixture.Component->QueueNotification(Active);
	}
	Fixture.Component->QueueNotification(Pending);
	Fixture.Component->EndPlay(EEndPlayReason::Destroyed);
	const int32 CountAtTeardown = Fixture.Recorder->Titles.Num();
	Fixture.Component->QueueNotification(Notification(TEXT("AfterTeardown")));
	Fixture.Advance(10.f);
	TestEqual(TEXT("Teardown prevents queued callbacks"), Fixture.Recorder->Titles.Num(), CountAtTeardown);
	TestEqual(TEXT("Teardown releases queue ownership"), Pending.GetSharedReferenceCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenNotificationRepeatedInstanceTest, "Limen.Core.Notifications.RepeatedInstanceCapacity",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** @brief Verifies that each activation of a repeated instance occupies its own slot and timer. */
bool FLimenNotificationRepeatedInstanceTest::RunTest(const FString& Parameters)
{
	FNotificationRuntimeWorld Fixture;
	FindFProperty<FBoolProperty>(Fixture.Component->GetClass(), TEXT("bIgnoreDuplicate"))->SetPropertyValue_InContainer(Fixture.Component, false);
	FindFProperty<FIntProperty>(Fixture.Component->GetClass(), TEXT("MaxConsecutiveNotifications"))->SetPropertyValue_InContainer(Fixture.Component, 2);
	const auto Repeated = Notification(TEXT("Repeated"));
	Fixture.Component->QueueNotification(Repeated);
	Fixture.Component->QueueNotification(Repeated);
	Fixture.Component->QueueNotification(Notification(TEXT("Second"), 1.f));
	Fixture.Component->QueueNotification(Notification(TEXT("Third"), 1.f));
	Fixture.Component->QueueNotification(Notification(TEXT("Fourth"), 1.f));
	TestEqual(TEXT("Both activations of one instance count toward the limit"), Fixture.Recorder->Titles.Num(), 2);
	Fixture.Advance(0.21f);
	TestEqual(TEXT("Limit still holds after both timers expire"), Fixture.Recorder->Titles.Num(), 4);
	Fixture.Advance(1.01f);
	TestEqual(TEXT("Remaining notification displays once a slot is free"), Fixture.Recorder->Titles.Num(), 5);
	return true;
}

#endif