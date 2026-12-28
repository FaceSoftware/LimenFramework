// Copyright Face Software. All Rights Reserved.

/** @brief Automation tests for ULimenListenForKeyInput: world isolation, repeated activation, validation and cleanup. */
#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenAsyncInputTestTypes.h"
#include "BlueprintAsyncActions/LimenListenForKeyInput.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"

namespace
{

/** @brief RAII fixture creating an isolated game world with its own world context. */
struct FAsyncInputWorld
{
	/** @brief Isolated game world owned by this fixture. */
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	/** @brief Creates the world and makes it current for the engine. */
	FAsyncInputWorld() { GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World); }
	/** @brief Destroys the world and its context. */
	~FAsyncInputWorld()
	{
		if (World)
		{
			World->DestroyWorld(false);
			GEngine->DestroyWorldContext(World);
		}
	}
};

}

/** @brief Verifies that a key-input timeout only accumulates time from ticks of its own world. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAsyncInputWorldTest, "Limen.Core.AsyncInput.WorldIsolation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenAsyncInputWorldTest::RunTest(const FString& Parameters)
{
	FAsyncInputWorld Fixture;
	FAsyncInputWorld Other;
	APlayerController* Controller = Fixture.World->SpawnActor<APlayerController>();
	TStrongObjectPtr<ULimenAsyncInputTestProbe> Probe(NewObject<ULimenAsyncInputTestProbe>());
	FListenForKeyInputDelegate Timeout;
	Timeout.BindDynamic(Probe.Get(), &ULimenAsyncInputTestProbe::TimedOut);
	TStrongObjectPtr<ULimenListenForKeyInput> Action(ULimenListenForKeyInput::ListenForKeyInput(Fixture.World, Controller,
		EKeys::SpaceBar, 1.0f, {}, {}, Timeout));
	if (!TestNotNull(TEXT("Input action"), Action.Get())) { return false; }
	Action->Activate();
	FWorldDelegates::OnWorldTickStart.Broadcast(Other.World, LEVELTICK_All, 2.0f);
	TestEqual(TEXT("Another world's tick does not consume timeout"), Probe->Timeouts, 0);
	FWorldDelegates::OnWorldTickStart.Broadcast(Fixture.World, LEVELTICK_All, 0.5f);
	TestEqual(TEXT("Half the correct-world timeout remains"), Probe->Timeouts, 0);
	FWorldDelegates::OnWorldTickStart.Broadcast(Fixture.World, LEVELTICK_All, 0.6f);
	TestEqual(TEXT("Correct-world elapsed time completes once"), Probe->Timeouts, 1);
	FWorldDelegates::OnWorldTickStart.Broadcast(Fixture.World, LEVELTICK_All, 2.0f);
	TestEqual(TEXT("Completed action stays complete"), Probe->Timeouts, 1);
	return true;
}

/** @brief Verifies that repeated Activate() calls neither double-count elapsed time nor complete twice. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAsyncInputRepeatedActivationTest, "Limen.Core.AsyncInput.RepeatedActivation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenAsyncInputRepeatedActivationTest::RunTest(const FString& Parameters)
{
	FAsyncInputWorld Fixture;
	APlayerController* Controller = Fixture.World->SpawnActor<APlayerController>();
	TStrongObjectPtr<ULimenAsyncInputTestProbe> Probe(NewObject<ULimenAsyncInputTestProbe>());
	FListenForKeyInputDelegate Timeout;
	Timeout.BindDynamic(Probe.Get(), &ULimenAsyncInputTestProbe::TimedOut);
	TStrongObjectPtr<ULimenListenForKeyInput> Action(ULimenListenForKeyInput::ListenForKeyInput(Fixture.World, Controller,
		EKeys::SpaceBar, 1.0f, {}, {}, Timeout));
	Action->Activate();
	Action->Activate();
	FWorldDelegates::OnWorldTickStart.Broadcast(Fixture.World, LEVELTICK_All, 0.6f);
	TestEqual(TEXT("Repeated activation does not double-count elapsed time"), Probe->Timeouts, 0);
	FWorldDelegates::OnWorldTickStart.Broadcast(Fixture.World, LEVELTICK_All, 0.6f);
	TestEqual(TEXT("Repeated activation invokes one completion"), Probe->Timeouts, 1);
	Action->Activate();
	FWorldDelegates::OnWorldTickStart.Broadcast(Fixture.World, LEVELTICK_All, 2.0f);
	TestEqual(TEXT("A completed action cannot be reactivated"), Probe->Timeouts, 1);
	return true;
}

/** @brief Verifies that invalid world/controller combinations are rejected at creation time. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAsyncInputValidationTest, "Limen.Core.AsyncInput.InvalidController",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenAsyncInputValidationTest::RunTest(const FString& Parameters)
{
	FAsyncInputWorld Fixture;
	FAsyncInputWorld Other;
	APlayerController* OtherController = Other.World->SpawnActor<APlayerController>();
	TestNull(TEXT("Missing world rejected"), ULimenListenForKeyInput::ListenForKeyInput(nullptr, OtherController, EKeys::SpaceBar, 1.0f, {}, {}, {}));
	TestNull(TEXT("Missing controller rejected"), ULimenListenForKeyInput::ListenForKeyInput(Fixture.World, nullptr, EKeys::SpaceBar, 1.0f, {}, {}, {}));
	TestNull(TEXT("Controller from another world rejected"), ULimenListenForKeyInput::ListenForKeyInput(Fixture.World, OtherController, EKeys::SpaceBar, 1.0f, {}, {}, {}));
	return true;
}

/** @brief Verifies that destroying the world detaches the action's tick and cleanup callbacks. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAsyncInputWorldCleanupTest, "Limen.Core.AsyncInput.WorldCleanup",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenAsyncInputWorldCleanupTest::RunTest(const FString& Parameters)
{
	FAsyncInputWorld Fixture;
	APlayerController* Controller = Fixture.World->SpawnActor<APlayerController>();
	TStrongObjectPtr<ULimenAsyncInputTestProbe> Probe(NewObject<ULimenAsyncInputTestProbe>());
	FListenForKeyInputDelegate Timeout;
	Timeout.BindDynamic(Probe.Get(), &ULimenAsyncInputTestProbe::TimedOut);
	TStrongObjectPtr<ULimenListenForKeyInput> Action(ULimenListenForKeyInput::ListenForKeyInput(Fixture.World, Controller,
		EKeys::SpaceBar, 1.0f, {}, {}, Timeout));
	Action->Activate();
	TestTrue(TEXT("Active action listens to world ticks"), FWorldDelegates::OnWorldTickStart.IsBoundToObject(Action.Get()));
	Fixture.World->DestroyWorld(false);
	GEngine->DestroyWorldContext(Fixture.World);
	Fixture.World = nullptr;
	TestFalse(TEXT("World cleanup detaches tick callback"), FWorldDelegates::OnWorldTickStart.IsBoundToObject(Action.Get()));
	TestFalse(TEXT("World cleanup detaches its own callback"), FWorldDelegates::OnWorldCleanup.IsBoundToObject(Action.Get()));
	TestEqual(TEXT("World cleanup is cancellation, not timeout"), Probe->Timeouts, 0);
	Action->Activate();
	TestFalse(TEXT("Ended action cannot register on a new world"), FWorldDelegates::OnWorldTickStart.IsBoundToObject(Action.Get()));
	return true;
}

#endif