// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenLevelTransitionTestTypes.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Subsystems/LimenLevelTransitionSubsystem.h"
#include "TimerManager.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"

/**
 * @brief Friend access helper exposing the Lyra-like liaison's private state to tests.
 */
struct FLimenLevelTransitionTestAccess
{
	/** @brief Resets the cache and installs the given parameters as the current transition's settings. */
	static void Begin(ULimenLyraLikeLoadingScreenLiaison* Liaison, ULimenLoadingScreenParameters* Settings)
	{
		Liaison->Cache = {};
		Liaison->CurrentLoadingScreenSettings = TStrongObjectPtr<ULimenLoadingScreenParameters>(Settings);
	}
	/** @brief Returns whether the liaison currently considers a loading screen pending. */
	static bool Pending(ULimenLyraLikeLoadingScreenLiaison* Liaison) { return Liaison->ShouldShowLoadingScreen(); }
	/** @brief Invokes the private PreLoadMap handler for the given map. */
	static void PreLoad(ULimenLyraLikeLoadingScreenLiaison* Liaison, const FWorldContext& Context, const FString& Map)
	{
		Liaison->HandlePreLoadMap(Context, Map);
	}
	/** @brief Installs parameters and fires the private movie-playback-started handler. */
	static void StartMovie(ULimenMoviePlayerLoadingScreenLiaison* Liaison, ULimenLoadingScreenParameters* Settings)
	{
		Liaison->CurrentLoadingScreenSettings = TStrongObjectPtr<ULimenLoadingScreenParameters>(Settings);
		Liaison->HandleMoviePlaybackStarted();
	}
	/** @brief Fires the private movie-playback-finished handler. */
	static void FinishMovie(ULimenMoviePlayerLoadingScreenLiaison* Liaison) { Liaison->HandleMoviePlaybackFinished(); }
};

namespace
{
	/**
	 * @brief RAII fixture creating a minimal game world with a timer manager for transition tests.
	 */
	struct FTransitionWorld
	{
		/** @brief Preserves the global frame counter while the fixture is alive. */
		TGuardValue<uint64> FrameScope{GFrameCounter, GFrameCounter};
		/** @brief Minimal game world used by transition tests. */
		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
		/** @brief Registers and initializes the world context and timer manager. */
		FTransitionWorld()
		{
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			Advance(0.f);
		}
		/** @brief Destroys the fixture world and unregisters its world context. */
		~FTransitionWorld() { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); }
		/** @brief Advances the frame counter and ticks the world's timer manager by the given seconds. */
		void Advance(float Seconds) { ++GFrameCounter; World->GetTimerManager().Tick(Seconds); }
	};
}

/** @brief Verifies async initializers block completion exactly once each, including late joiners and component initializers. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTransitionInitializerTest,
	"Limen.Core.LevelTransitions.ZeroMultipleAndLateInitializers",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLimenTransitionInitializerTest::RunTest(const FString& Parameters)
{
	FTransitionWorld Fixture;
	TStrongObjectPtr<ULimenTransitionTestLiaison> Liaison(NewObject<ULimenTransitionTestLiaison>());
	Liaison->TestWorld = Fixture.World;
	auto* Settings = NewObject<ULimenTransitionTestParameters>(Liaison.Get());
	FLimenLevelTransitionTestAccess::Begin(Liaison.Get(), Settings);
	TestFalse(TEXT("Zero initializers do not block"), FLimenLevelTransitionTestAccess::Pending(Liaison.Get()));
	auto* First = Fixture.World->SpawnActor<ALimenTransitionTestInitializer>();
	auto* Second = Fixture.World->SpawnActor<ALimenTransitionTestInitializer>();
	First->DispatchBeginPlay();
	Second->DispatchBeginPlay();
	TestTrue(TEXT("Working initializers block completion"), FLimenLevelTransitionTestAccess::Pending(Liaison.Get()));
	First->bWorking = false;
	First->bWorking = false;
	TestTrue(TEXT("Duplicate completion cannot release another initializer"), FLimenLevelTransitionTestAccess::Pending(Liaison.Get()));
	FTimerHandle Completion;
	Fixture.World->GetTimerManager().SetTimer(Completion, [Second] { Second->bWorking = false; }, 0.2f, false);
	Fixture.Advance(0.1f);
	TestTrue(TEXT("Still pending before actual timer completion"), FLimenLevelTransitionTestAccess::Pending(Liaison.Get()));
	Fixture.Advance(0.11f);
	TestFalse(TEXT("All initializers finished"), FLimenLevelTransitionTestAccess::Pending(Liaison.Get()));
	TestTrue(TEXT("Native interface was polled"), First->Polls > 0 && Second->Polls > 0);
	auto* Late = Fixture.World->SpawnActor<ALimenTransitionTestInitializer>();
	Late->DispatchBeginPlay();
	TestTrue(TEXT("Late initializer participates before completion"), FLimenLevelTransitionTestAccess::Pending(Liaison.Get()));
	Late->Destroy();
	TestFalse(TEXT("Destroyed initializer cannot hold transition"), FLimenLevelTransitionTestAccess::Pending(Liaison.Get()));
	auto* Component = NewObject<ULimenTransitionTestInitializerComponent>(First);
	First->AddInstanceComponent(Component);
	Component->RegisterComponent();
	TestTrue(TEXT("Registered component initializer holds transition"), FLimenLevelTransitionTestAccess::Pending(Liaison.Get()));
	Component->DestroyComponent();
	TestFalse(TEXT("Destroyed component releases transition"), FLimenLevelTransitionTestAccess::Pending(Liaison.Get()));
	return true;
}

/** @brief Verifies completion fires exactly once per transition and teardown detaches all delegates safely. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTransitionCompletionTest,
	"Limen.Core.LevelTransitions.CompletionOnceRepeatedAndTeardown",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLimenTransitionCompletionTest::RunTest(const FString& Parameters)
{
	FTransitionWorld Fixture;
	TStrongObjectPtr<ULimenTransitionTestLiaison> Liaison(NewObject<ULimenTransitionTestLiaison>());
	Liaison->TestWorld = Fixture.World;
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>> Screens;
	TSoftObjectPtr<ULimenLoadingScreenParameters> Default;
	Liaison->Initialize(&Screens, &Default);
	auto* Settings = NewObject<ULimenTransitionTestParameters>(Liaison.Get());
	auto* Initializer = Fixture.World->SpawnActor<ALimenTransitionTestInitializer>();
	Initializer->DispatchBeginPlay();
	int32 Completions = 0;
	Liaison->GetLoadingCompletedDelegate().AddLambda([&Completions] { ++Completions; });
	FLimenLevelTransitionTestAccess::Begin(Liaison.Get(), Settings);
	Liaison->Tick(0.f);
	TestEqual(TEXT("No premature callback"), Completions, 0);
	Initializer->bWorking = false;
	Liaison->Tick(0.f);
	Liaison->Tick(0.f);
	TestEqual(TEXT("Completion is delivered exactly once"), Completions, 1);
	FLimenLevelTransitionTestAccess::Begin(Liaison.Get(), Settings);
	Liaison->Tick(0.f);
	TestEqual(TEXT("Next transition gets its own completion"), Completions, 2);
	FLimenLevelTransitionTestAccess::Begin(Liaison.Get(), Settings);
	Initializer->bWorking = true;
	FTimerHandle LateCompletion;
	Fixture.World->GetTimerManager().SetTimer(LateCompletion, [Initializer] { Initializer->bWorking = false; }, 0.1f, false);
	Liaison->Deinitialize();
	TestFalse(TEXT("Map preload delegate detached"), FCoreUObjectDelegates::PreLoadMapWithContext.IsBoundToObject(Liaison.Get()));
	TestFalse(TEXT("Map postload delegate detached"), FCoreUObjectDelegates::PostLoadMapWithWorld.IsBoundToObject(Liaison.Get()));
	Fixture.Advance(0.2f);
	TestFalse(TEXT("Late initializer really completed"), Initializer->bWorking);
	Liaison->Tick(1.f);
	TestEqual(TEXT("Late completion after teardown is ignored"), Completions, 2);
	TestTrue(TEXT("Teardown releases settings"), Liaison->GetCurrentLoadingScreenParameters() == nullptr);
	TestFalse(TEXT("Teardown disables ticking"), Liaison->IsTickable());
	Liaison->Deinitialize();
	return true;
}

/** @brief Verifies per-map settings selection, fallback usage and safe handling of missing worlds/settings. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTransitionSelectionTest,
	"Limen.Core.LevelTransitions.RepeatedSelectionAndMissingWorld",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLimenTransitionSelectionTest::RunTest(const FString& Parameters)
{
	FTransitionWorld Fixture;
	TStrongObjectPtr<ULimenLyraLikeLoadingScreenLiaison> Liaison(NewObject<ULimenLyraLikeLoadingScreenLiaison>());
	TStrongObjectPtr<ULimenTransitionTestParameters> Specific(NewObject<ULimenTransitionTestParameters>());
	TStrongObjectPtr<ULimenTransitionTestParameters> Fallback(NewObject<ULimenTransitionTestParameters>());
	TStrongObjectPtr<ULimenTransitionTestParameters> Suffixed(NewObject<ULimenTransitionTestParameters>());
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>> Screens;
	Screens.Add(TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/Tests/TransitionA.TransitionA"))), TSoftObjectPtr<ULimenLoadingScreenParameters>(Specific.Get()));
	TSoftObjectPtr<ULimenLoadingScreenParameters> Default(Fallback.Get());
	Liaison->Initialize(&Screens, &Default);
	const FWorldContext& Context = *GEngine->GetWorldContextFromWorld(Fixture.World);
	FLimenLevelTransitionTestAccess::PreLoad(Liaison.Get(), Context, TEXT("/Game/Tests/TransitionA"));
	TestTrue(TEXT("Specific settings selected"), Liaison->GetCurrentLoadingScreenParameters() == Specific.Get());
	FLimenLevelTransitionTestAccess::PreLoad(Liaison.Get(), Context, TEXT("/Game/Tests/TransitionA_02"));
	TestTrue(TEXT("Unlisted map sharing a prefix uses fallback"), Liaison->GetCurrentLoadingScreenParameters() == Fallback.Get());
	Screens.Add(TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/Tests/TransitionA_02.TransitionA_02"))), TSoftObjectPtr<ULimenLoadingScreenParameters>(Suffixed.Get()));
	FLimenLevelTransitionTestAccess::PreLoad(Liaison.Get(), Context, TEXT("/Game/Tests/TransitionA_02"));
	TestTrue(TEXT("Longer map name selects its own settings"), Liaison->GetCurrentLoadingScreenParameters() == Suffixed.Get());
	FLimenLevelTransitionTestAccess::PreLoad(Liaison.Get(), Context, TEXT("/Game/Tests/TransitionA"));
	TestTrue(TEXT("Shorter map name keeps its own settings"), Liaison->GetCurrentLoadingScreenParameters() == Specific.Get());
	FLimenLevelTransitionTestAccess::PreLoad(Liaison.Get(), Context, TEXT("/Game/Tests/UEDPIE_0_TransitionA"));
	TestTrue(TEXT("PIE prefix is ignored"), Liaison->GetCurrentLoadingScreenParameters() == Specific.Get());
	FLimenLevelTransitionTestAccess::PreLoad(Liaison.Get(), Context, TEXT("/Game/Tests/TransitionB"));
	TestTrue(TEXT("Unmatched next transition uses fallback, not previous settings"), Liaison->GetCurrentLoadingScreenParameters() == Fallback.Get());
	TestFalse(TEXT("Missing world is safe and cannot wait on initializers"), FLimenLevelTransitionTestAccess::Pending(Liaison.Get()));
	Default.Reset();
	FLimenLevelTransitionTestAccess::PreLoad(Liaison.Get(), Context, TEXT("/Game/Tests/TransitionC"));
	TestTrue(TEXT("Missing settings do not retain previous settings"), Liaison->GetCurrentLoadingScreenParameters() == nullptr);
	Liaison->Deinitialize();
	return true;
}

/** @brief Verifies the subsystem behaves safely when no backend liaison is configured, including repeated teardown. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTransitionAbsentBackendTest,
	"Limen.Core.LevelTransitions.AbsentBackendAndRepeatedTeardown",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLimenTransitionAbsentBackendTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<UGameInstance> GameInstance(NewObject<UGameInstance>());
	TStrongObjectPtr<ULimenLevelTransitionSubsystem> Subsystem(NewObject<ULimenLevelTransitionSubsystem>(GameInstance.Get()));
	TestFalse(TEXT("Absent backend is inactive"), Subsystem->IsLoadingScreenActive());
	TestEqual(TEXT("Absent backend has no remaining work"), Subsystem->GetPSOsLeft(), 0);
	TestEqual(TEXT("Absent backend has no total work"), Subsystem->GetTotalPSOs(), 0);
	TestTrue(TEXT("Absent backend has no settings"), Subsystem->GetCurrentLoadingScreenParameters() == nullptr);
	Subsystem->Deinitialize();
	Subsystem->Deinitialize();
	return true;
}

/** @brief Verifies movie player activation/deactivation lifecycle and that late or duplicate finish callbacks are ignored. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTransitionMovieLifecycleTest,
	"Limen.Core.LevelTransitions.MovieLifecycleAndTeardown",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLimenTransitionMovieLifecycleTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<ULimenMoviePlayerLoadingScreenLiaison> Liaison(NewObject<ULimenMoviePlayerLoadingScreenLiaison>());
	TStrongObjectPtr<ULimenTransitionTestParameters> Settings(NewObject<ULimenTransitionTestParameters>());
	int32 Completions = 0;
	Liaison->GetLoadingCompletedDelegate().AddLambda([&Completions] { ++Completions; });
	FLimenLevelTransitionTestAccess::StartMovie(Liaison.Get(), Settings.Get());
	TestTrue(TEXT("Native playback-start callback activates transition"), Liaison->IsLoadingScreenActive());
	FLimenLevelTransitionTestAccess::FinishMovie(Liaison.Get());
	TestFalse(TEXT("Native finish deactivates transition"), Liaison->IsLoadingScreenActive());
	TestTrue(TEXT("Finish releases parameters"), Liaison->GetCurrentLoadingScreenParameters() == nullptr);
	FLimenLevelTransitionTestAccess::StartMovie(Liaison.Get(), Settings.Get());
	TestTrue(TEXT("Repeated transition is active"), Liaison->IsLoadingScreenActive());
	Liaison->Deinitialize();
	TestFalse(TEXT("Teardown deactivates an in-progress transition"), Liaison->IsLoadingScreenActive());
	TestTrue(TEXT("Teardown releases parameters"), Liaison->GetCurrentLoadingScreenParameters() == nullptr);
	FLimenLevelTransitionTestAccess::FinishMovie(Liaison.Get());
	FLimenLevelTransitionTestAccess::FinishMovie(Liaison.Get());
	TestEqual(TEXT("Late and duplicate finish cannot announce readiness"), Completions, 0);
	Liaison->Deinitialize();
	return true;
}

#endif