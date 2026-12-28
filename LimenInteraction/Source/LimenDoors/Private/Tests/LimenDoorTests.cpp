// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenDoorTestTypes.h"
#include "Components/BoxComponent.h"
#include "Components/LimenLock.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

namespace
{
	/** Creates and destroys a game world for one door automation test. */
	struct FDoorTestWorld
	{
		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false); ///< World hosting test actors.
		/** Registers the new world and initializes actors for play. */
		FDoorTestWorld()
		{
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
		}
		/** Destroys the world and removes its engine context. */
		~FDoorTestWorld()
		{
			World->DestroyWorld(false);
			GEngine->DestroyWorldContext(World);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDoorTransitionsTest, "Limen.Interaction.Doors.WorldTransitions",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies door start states, transitions, and transition event counts. */
bool FLimenDoorTransitionsTest::RunTest(const FString& Parameters)
{
	FDoorTestWorld Fixture;
	ALimenDoorTestActor* Door = Fixture.World->SpawnActor<ALimenDoorTestActor>();
	if (!TestNotNull(TEXT("Door spawned"), Door)) { return false; }
	TArray<ELimenDoorState> States;
	Door->OnDoorStateChanged.AddLambda([&States](ELimenDoorState State) { States.Add(State); });
	Door->DispatchBeginPlay();
	TestTrue(TEXT("Default BeginPlay closes door"), Door->GetDoorState() == ELimenDoorState::Closed);
	Door->CloseDoorWithoutAnimation();
	TestEqual(TEXT("Redundant close emits no event"), States.Num(), 1);
	Door->OpenDoor();
	Door->OpenDoor();
	TestTrue(TEXT("Open animation starts"), Door->GetDoorState() == ELimenDoorState::Opening);
	TestFalse(TEXT("Opening is not fully open"), Door->IsOpen());
	TestEqual(TEXT("Repeated open does not restart animation"), States.Num(), 2);
	Door->NotifyAnimationFinished(true);
	TestTrue(TEXT("Animation completion opens door"), Door->IsOpen());
	Door->ToggleOpenState();
	TestTrue(TEXT("Toggle starts closing"), Door->GetDoorState() == ELimenDoorState::Closing);
	Door->CloseDoor();
	TestEqual(TEXT("Repeated close emits no event"), States.Num(), 4);
	Door->NotifyAnimationFinished(false);
	TestTrue(TEXT("Close animation finishes closed"), Door->GetDoorState() == ELimenDoorState::Closed);
	Door->OpenDoorWithoutAnimation();
	Door->OpenDoorWithoutAnimation();
	TestTrue(TEXT("Instant open completes immediately"), Door->IsOpen());
	TestEqual(TEXT("Every actual transition broadcasts once"), States.Num(), 6);
	Door->OnDoorStateChanged.Clear();
	ALimenDoorTestActor* OpenDoor = Fixture.World->SpawnActor<ALimenDoorTestActor>();
	if (!TestNotNull(TEXT("Start-open door spawned"), OpenDoor)) { return false; }
	OpenDoor->SetStartOpen(true);
	OpenDoor->DispatchBeginPlay();
	TestTrue(TEXT("Start-open configuration applied during BeginPlay"), OpenDoor->IsOpen());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenLockWorldTest, "Limen.Interaction.Doors.LockKeywordsAndEvents",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies lock keyword validation, state transitions, and activation behavior. */
bool FLimenLockWorldTest::RunTest(const FString& Parameters)
{
	FDoorTestWorld Fixture;
	ALimenDoorTestActor* Door = Fixture.World->SpawnActor<ALimenDoorTestActor>();
	if (!TestNotNull(TEXT("Lock owner spawned"), Door)) { return false; }
	ULimenLock* Lock = Door->GetOutsideLock();
	Lock->SetStartLocked(true);
	Lock->SetKeyword(TEXT("TestKey"));
	Door->DispatchBeginPlay();
	TestTrue(TEXT("Active lock starts locked"), Lock->IsLocked());
	int32 Unlocked = 0;
	int32 Locked = 0;
	Lock->OnUnlocked.AddLambda([&](AController* Controller, APawn* Pawn) { ++Unlocked; });
	Lock->OnLocked.AddLambda([&](AController* Controller, APawn* Pawn) { ++Locked; });
	TestFalse(TEXT("Wrong key rejected"), Lock->ChangeLockedState(nullptr, nullptr, FName(TEXT("Wrong")), false));
	TestTrue(TEXT("Rejected key preserves lock"), Lock->IsLocked());
	TestEqual(TEXT("Rejected key emits no unlock"), Unlocked, 0);
	TestTrue(TEXT("Matching key unlocks"), Lock->ChangeLockedState(nullptr, nullptr, FName(TEXT("TestKey")), false));
	TestTrue(TEXT("Repeated desired state succeeds"), Lock->ChangeLockedState(nullptr, nullptr, FName(TEXT("Wrong")), false));
	TestEqual(TEXT("Unlock event emitted once"), Unlocked, 1);
	TestTrue(TEXT("Matching key relocks"), Lock->ChangeLockedState(nullptr, nullptr, FName(TEXT("TestKey")), true));
	TestEqual(TEXT("Lock event emitted once"), Locked, 1);
	Lock->Deactivate();
	TestFalse(TEXT("Inactive lock does not block handle"), Lock->IsLocked());
	TestFalse(TEXT("Inactive lock rejects state change"), Lock->ChangeLockedState(nullptr, nullptr, FName(TEXT("TestKey")), false));
	TestEqual(TEXT("Inactive change emits no unlock"), Unlocked, 1);
	Lock->OnUnlocked.Clear();
	Lock->OnLocked.Clear();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDoorKeySafetyTest, "Limen.Interaction.Doors.MissingWrongAndMatchingKeys",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies missing, wrong, and matching keys across inside and outside handles. */
bool FLimenDoorKeySafetyTest::RunTest(const FString& Parameters)
{
	FDoorTestWorld Fixture;
	ALimenDoorTestActor* Door = Fixture.World->SpawnActor<ALimenDoorTestActor>();
	ALimenDoorTestKey* Key = Fixture.World->SpawnActor<ALimenDoorTestKey>();
	if (!TestNotNull(TEXT("Door spawned"), Door) || !TestNotNull(TEXT("Key spawned"), Key)) { return false; }
	Door->GetInsideLock()->SetStartLocked(true);
	Door->GetOutsideLock()->SetStartLocked(true);
	Door->GetInsideLock()->SetKeyword(TEXT("Inside"));
	Door->GetOutsideLock()->SetKeyword(TEXT("Outside"));
	Door->DispatchBeginPlay();
	Door->InteractInsideHandle(nullptr, nullptr);
	TestTrue(TEXT("Missing inside key keeps door locked"), Door->IsAnyHandleLocked());
	TestFalse(TEXT("Missing key reports failure"), Door->bLastUnlockSucceeded);
	TestTrue(TEXT("Inside key lookup uses inside lock"), Door->LastLockContext == Door->GetInsideLock());
	Door->InteractOutsideHandle(nullptr, nullptr);
	TestFalse(TEXT("Missing outside key reports failure"), Door->bLastUnlockSucceeded);
	Door->TestKey = Key;
	Key->SetTestKeyword(TEXT("Wrong"));
	Door->InteractOutsideHandle(nullptr, nullptr);
	TestTrue(TEXT("Wrong key preserves both locks"), Door->GetInsideLock()->IsLocked() && Door->GetOutsideLock()->IsLocked());
	Key->SetTestKeyword(TEXT("Inside"));
	TestEqual(TEXT("Key exposes configured keyword"), Key->GetKeyword(), FName(TEXT("Inside")));
	Door->InteractInsideHandle(nullptr, nullptr);
	TestFalse(TEXT("Matching inside key unlocks both handles"), Door->IsAnyHandleLocked());
	TestTrue(TEXT("Successful unlock reported"), Door->bLastUnlockSucceeded);
	TestEqual(TEXT("Each locked interaction reports once"), Door->UnlockAttempts, 4);
	Door->InteractOutsideHandle(nullptr, nullptr);
	TestTrue(TEXT("Unlocked handle opens door"), Door->GetDoorState() == ELimenDoorState::Opening);
	Door->CloseDoorWithoutAnimation();
	Door->GetInsideLock()->SetLockedState(true);
	Door->GetOutsideLock()->SetLockedState(true);
	Key->SetTestKeyword(TEXT("Outside"));
	Door->InteractOutsideHandle(nullptr, nullptr);
	TestFalse(TEXT("Matching outside key unlocks both handles"), Door->IsAnyHandleLocked());
	TestTrue(TEXT("Outside key lookup uses outside lock"), Door->LastLockContext == Door->GetOutsideLock());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDoorInsideKeyTest, "Limen.Interaction.Doors.InsideKeyWithUnlockedInsideLock",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies only the matching inside key releases the outside lock from an unlocked inside handle. */
bool FLimenDoorInsideKeyTest::RunTest(const FString& Parameters)
{
	FDoorTestWorld Fixture;
	ALimenDoorTestActor* Door = Fixture.World->SpawnActor<ALimenDoorTestActor>();
	ALimenDoorTestKey* Key = Fixture.World->SpawnActor<ALimenDoorTestKey>();
	if (!TestNotNull(TEXT("Door spawned"), Door) || !TestNotNull(TEXT("Key spawned"), Key)) { return false; }
	Door->GetOutsideLock()->SetStartLocked(true);
	Door->GetInsideLock()->SetKeyword(TEXT("Inside"));
	Door->GetOutsideLock()->SetKeyword(TEXT("Outside"));
	Door->DispatchBeginPlay();
	Door->TestKey = Key;
	Key->SetTestKeyword(TEXT("Wrong"));
	Door->InteractInsideHandle(nullptr, nullptr);
	TestTrue(TEXT("Wrong key preserves outside lock"), Door->GetOutsideLock()->IsLocked());
	TestFalse(TEXT("Wrong key reports failure"), Door->bLastUnlockSucceeded);
	Key->SetTestKeyword(TEXT("Inside"));
	Door->InteractInsideHandle(nullptr, nullptr);
	TestFalse(TEXT("Matching inside key releases outside lock"), Door->IsAnyHandleLocked());
	TestTrue(TEXT("Matching key reports success"), Door->bLastUnlockSucceeded);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDoorUnlockAllTest, "Limen.Interaction.Doors.UnlockAllLocks",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies releasing all locks with null, wrong, and matching keys. */
bool FLimenDoorUnlockAllTest::RunTest(const FString& Parameters)
{
	FDoorTestWorld Fixture;
	ALimenDoorTestActor* Door = Fixture.World->SpawnActor<ALimenDoorTestActor>();
	ALimenDoorTestKey* Key = Fixture.World->SpawnActor<ALimenDoorTestKey>();
	if (!TestNotNull(TEXT("Door spawned"), Door) || !TestNotNull(TEXT("Key spawned"), Key)) { return false; }
	Door->GetInsideLock()->SetStartLocked(true);
	Door->GetOutsideLock()->SetStartLocked(true);
	Door->GetInsideLock()->SetKeyword(TEXT("Inside"));
	Door->GetOutsideLock()->SetKeyword(TEXT("Outside"));
	Door->DispatchBeginPlay();
	Door->UnlockAllLocks(nullptr, nullptr, nullptr);
	TestTrue(TEXT("Null key preserves both locks"), Door->GetInsideLock()->IsLocked() && Door->GetOutsideLock()->IsLocked());
	Key->SetTestKeyword(TEXT("Wrong"));
	Door->UnlockAllLocks(Key, nullptr, nullptr);
	TestTrue(TEXT("Wrong key preserves both locks"), Door->GetInsideLock()->IsLocked() && Door->GetOutsideLock()->IsLocked());
	Key->SetTestKeyword(TEXT("Inside"));
	Door->UnlockAllLocks(Key, nullptr, nullptr);
	TestFalse(TEXT("Matching inside key releases both locks"), Door->IsAnyHandleLocked());
	Door->GetOutsideLock()->SetLockedState(true);
	Key->SetTestKeyword(TEXT("Wrong"));
	Door->UnlockAllLocks(Key, nullptr, nullptr);
	TestTrue(TEXT("Unlocked inside lock does not accept a wrong key"), Door->GetOutsideLock()->IsLocked());
	Door->GetInsideLock()->SetLockedState(true);
	Key->SetTestKeyword(TEXT("Outside"));
	Door->UnlockAllLocks(Key, nullptr, nullptr);
	TestFalse(TEXT("Matching outside key releases both locks"), Door->IsAnyHandleLocked());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDoorReentrancyTest, "Limen.Interaction.Doors.SynchronousCompletionAndReversal",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies state order when listeners or animation events complete or reverse a transition. */
bool FLimenDoorReentrancyTest::RunTest(const FString& Parameters)
{
	FDoorTestWorld Fixture;
	ALimenDoorTestActor* Door = Fixture.World->SpawnActor<ALimenDoorTestActor>();
	if (!TestNotNull(TEXT("Door spawned"), Door)) { return false; }
	Door->DispatchBeginPlay();
	TArray<ELimenDoorState> States;

	Door->OnDoorStateChanged.AddLambda([&States, Door](ELimenDoorState State)
	{
		States.Add(State);
		if (State == ELimenDoorState::Opening) { Door->NotifyAnimationFinished(true); }
		if (State == ELimenDoorState::Closing) { Door->NotifyAnimationFinished(false); }
	});
	Door->OpenDoor();
	TestTrue(TEXT("Listener completion leaves door open"), Door->IsOpen());
	Door->CloseDoor();
	TestTrue(TEXT("Listener completion leaves door closed"), Door->GetDoorState() == ELimenDoorState::Closed);
	TestTrue(TEXT("Listener completion keeps state order"), States == TArray<ELimenDoorState>({
		ELimenDoorState::Opening, ELimenDoorState::Open, ELimenDoorState::Closing, ELimenDoorState::Closed }));
	TestEqual(TEXT("Completed open skips stale animation"), Door->OpenAnimationCalls, 0);
	TestEqual(TEXT("Completed close skips stale animation"), Door->CloseAnimationCalls, 0);

	Door->OnDoorStateChanged.Clear();
	Door->OnDoorStateChanged.AddLambda([Door](ELimenDoorState State)
	{
		if (State == ELimenDoorState::Opening) { Door->CloseDoor(); }
	});
	Door->OpenDoor();
	TestTrue(TEXT("Listener reversal leaves door closing"), Door->GetDoorState() == ELimenDoorState::Closing);
	TestEqual(TEXT("Reversed open skips stale animation"), Door->OpenAnimationCalls, 0);
	TestEqual(TEXT("Reversal starts close animation"), Door->CloseAnimationCalls, 1);

	Door->OnDoorStateChanged.Clear();
	Door->NotifyAnimationFinished(false);
	States.Reset();
	Door->OnDoorStateChanged.AddLambda([&States](ELimenDoorState State) { States.Add(State); });
	Door->bFinishInsideAnimationEvent = true;
	Door->OpenDoor();
	TestTrue(TEXT("Completion inside open event leaves door open"), Door->IsOpen());
	Door->CloseDoor();
	TestTrue(TEXT("Completion inside close event leaves door closed"), Door->GetDoorState() == ELimenDoorState::Closed);
	TestTrue(TEXT("Completion inside event keeps state order"), States == TArray<ELimenDoorState>({
		ELimenDoorState::Opening, ELimenDoorState::Open, ELimenDoorState::Closing, ELimenDoorState::Closed }));
	Door->OnDoorStateChanged.Clear();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDoorNavigationTest, "Limen.Interaction.Doors.InstantTransitionNavigation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies start states and instant transitions update the tagged primitive's navigation relevance. */
bool FLimenDoorNavigationTest::RunTest(const FString& Parameters)
{
	FDoorTestWorld Fixture;
	for (const bool bStartOpen : { true, false })
	{
		ALimenDoorTestActor* Door = Fixture.World->SpawnActor<ALimenDoorTestActor>();
		if (!TestNotNull(TEXT("Door spawned"), Door)) { return false; }
		Door->DoorComponentTag = TEXT("DoorMesh");
		UBoxComponent* Primitive = NewObject<UBoxComponent>(Door);
		Primitive->ComponentTags.Add(Door->DoorComponentTag);
		Primitive->RegisterComponent();
		Primitive->SetCanEverAffectNavigation(!bStartOpen);
		Door->SetStartOpen(bStartOpen);
		Door->DispatchBeginPlay();
		TestEqual(TEXT("Start state applies navigation"), Primitive->CanEverAffectNavigation(), bStartOpen);
		Door->OpenDoorWithoutAnimation();
		TestTrue(TEXT("Instant open enables navigation effect"), Primitive->CanEverAffectNavigation());
		Door->CloseDoorWithoutAnimation();
		TestFalse(TEXT("Instant close disables navigation effect"), Primitive->CanEverAffectNavigation());
	}
	return true;
}

#endif