// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenTravelTestTypes.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameModeBase.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "MoviePlayer.h"
#include "Subsystems/LimenLevelTransitionSubsystem.h"
#include "UObject/GarbageCollection.h"

// Temporarily install the real production backend with in-memory parameters. The
// game instance, subsystem forwarding, map delegates, MoviePlayer and Slate stay real.
struct FLimenTravelTestAccess
{
	TWeakObjectPtr<ULimenLevelTransitionSubsystem> Subsystem;
	TStrongObjectPtr<ULimenLoadingScreenLiaison> PreviousBackend;
	FDelegateHandle PreviousProgress;
	FDelegateHandle PreviousCompletion;
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>> Screens;
	TSoftObjectPtr<ULimenLoadingScreenParameters> Default;

	FLimenTravelTestAccess(ULimenLevelTransitionSubsystem* InSubsystem, ULimenLoadingScreenParameters* Parameters)
		: Subsystem(InSubsystem), Default(Parameters)
	{
		PreviousBackend = MoveTemp(InSubsystem->Backend);
		PreviousProgress = InSubsystem->PSOProgressHandle;
		PreviousCompletion = InSubsystem->LoadingCompletedHandle;
		if (PreviousBackend.IsValid()) PreviousBackend->Deinitialize();
		InSubsystem->Backend = TStrongObjectPtr<ULimenLoadingScreenLiaison>(NewObject<ULimenMoviePlayerLoadingScreenLiaison>(InSubsystem));
		InSubsystem->PSOProgressHandle = InSubsystem->Backend->GetPSOProgressDelegate().AddUObject(InSubsystem, &ULimenLevelTransitionSubsystem::BackendPSOProgressNotify);
		InSubsystem->LoadingCompletedHandle = InSubsystem->Backend->GetLoadingCompletedDelegate().AddUObject(InSubsystem, &ULimenLevelTransitionSubsystem::BackendLoadingCompletedNotify);
		InSubsystem->Backend->Initialize(&Screens, &Default);
	}

	~FLimenTravelTestAccess()
	{
		if (auto* Instance = Subsystem.Get())
		{
			Instance->Backend->GetPSOProgressDelegate().Remove(Instance->PSOProgressHandle);
			Instance->Backend->GetLoadingCompletedDelegate().Remove(Instance->LoadingCompletedHandle);
			Instance->Backend->Deinitialize();
			Instance->Backend = MoveTemp(PreviousBackend);
			Instance->PSOProgressHandle = PreviousProgress;
			Instance->LoadingCompletedHandle = PreviousCompletion;
			if (Instance->Backend.IsValid()) Instance->Backend->Initialize(&Instance->LoadingScreens, &Instance->DefaultLoadingScreen);
		}
	}
};

namespace LimenTravelTests
{
	UWorld* FindGameWorld()
	{
		if (!GEngine) return nullptr;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::Game && Context.World() && Context.OwningGameInstance && Context.World()->HasBegunPlay()) return Context.World();
		}
		return nullptr;
	}

	class FTravelCommand final : public IAutomationLatentCommand
	{
	public:
		FTravelCommand(FAutomationTestBase* InTest, UWorld* World, FString InMap, int32 InTransitions, float InTimeout, bool bInRendered)
			: Test(InTest), Instance(World->GetGameInstance()), Map(MoveTemp(InMap)), OriginalMap(World->GetOutermost()->GetName()),
			Transitions(InTransitions), Timeout(InTimeout), bRendered(bInRendered), PreviousPaintCalls(SLimenTravelPaintProbe::PaintCalls.load())
		{
			PreHandle = FCoreUObjectDelegates::PreLoadMapWithContext.AddLambda([this](const FWorldContext& Context, const FString&)
			{
				if (Context.OwningGameInstance == Instance.Get()) ++PreLoads;
			});
			PostHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddLambda([this](UWorld* Loaded)
			{
				if (Loaded && Loaded->GetGameInstance() == Instance.Get()) ++PostLoads;
			});
			FailureHandle = GEngine->OnTravelFailure().AddLambda([this](UWorld* FailedWorld, ETravelFailure::Type, const FString& Error)
			{
				if (!FailedWorld || FailedWorld->GetGameInstance() == Instance.Get()) Failure = Error;
			});
			if (bRendered)
			{
				Parameters = TStrongObjectPtr<ULimenTravelLoadingScreenParameters>(NewObject<ULimenTravelLoadingScreenParameters>());
				auto* Subsystem = World->GetGameInstance()->GetSubsystem<ULimenLevelTransitionSubsystem>();
				Fixture = MakeUnique<FLimenTravelTestAccess>(Subsystem, Parameters.Get());
				CompletionHandle = Subsystem->OnLoadingCompleted.AddLambda([this] { ++LoadingCompletions; });
				MovieStartedHandle = GetMoviePlayer()->OnMoviePlaybackStarted().AddLambda([this] { ++MovieStarts; });
				MovieFinishedHandle = GetMoviePlayer()->OnMoviePlaybackFinished().AddLambda([this] { ++MovieFinishes; });
				SlateGuardHandle = FSlateApplication::Get().OnPreTick().AddLambda([this](float)
				{
					if (IsInGameThread() && bPending && FPlatformTime::Seconds() - Start > Timeout)
					{
						Failure = TEXT("MoviePlayer wait exceeded the configured hang guard");
						GetMoviePlayer()->StopMovie();
						GetMoviePlayer()->ForceCompletion();
					}
				});
			}
		}

		virtual ~FTravelCommand() override
		{
			FCoreUObjectDelegates::PreLoadMapWithContext.Remove(PreHandle);
			FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostHandle);
			if (GEngine) GEngine->OnTravelFailure().Remove(FailureHandle);
			if (bRendered)
			{
				GetMoviePlayer()->OnMoviePlaybackStarted().Remove(MovieStartedHandle);
				GetMoviePlayer()->OnMoviePlaybackFinished().Remove(MovieFinishedHandle);
				if (FSlateApplication::IsInitialized()) FSlateApplication::Get().OnPreTick().Remove(SlateGuardHandle);
				if (Instance.IsValid())
				{
					if (auto* Subsystem = Instance->GetSubsystem<ULimenLevelTransitionSubsystem>()) Subsystem->OnLoadingCompleted.Remove(CompletionHandle);
				}
			}
			Fixture.Reset();
			if (ActiveSentinel.IsValid()) ActiveSentinel->Destroy();
			SLimenTravelPaintProbe::PaintCalls = PreviousPaintCalls;
		}

		virtual bool Update() override
		{
			if (!Failure.IsEmpty()) { Test->AddError(TEXT("Real travel failed: ") + Failure); return true; }
			if (!Instance.IsValid() || !Instance->GetWorld()) { Test->AddError(TEXT("Travel lost the game instance/world")); return true; }
			UWorld* World = Instance->GetWorld();
			if (!bPending)
			{
				if (Completed == Transitions && !bRestoring)
				{
					if (World->GetOutermost()->GetName() == OriginalMap) return true;
					bRestoring = true;
				}
				Probe = MakeShared<FLimenTravelActorProbe>();
				auto* Sentinel = World->SpawnActor<ALimenTravelSentinel>();
				if (!Test->TestNotNull(TEXT("Travel sentinel spawned in running world"), Sentinel)) return true;
				Sentinel->Probe = Probe;
				ActiveSentinel = Sentinel;
				Test->TestTrue(TEXT("Travel sentinel began play"), Sentinel->HasActorBegunPlay());
				PreviousWorld = World;
				BeforePre = PreLoads;
				BeforePost = PostLoads;
				BeforeCompletion = LoadingCompletions;
				BeforeStarts = MovieStarts;
				BeforeFinishes = MovieFinishes;
				SLimenTravelPaintProbe::PaintCalls = 0;
				Start = FPlatformTime::Seconds();
				bPending = true;
				// Absolute travel drops the launch URL options; isolate both workload and restoration from project game modes.
				UGameplayStatics::OpenLevel(World, FName(*(bRestoring ? OriginalMap : Map)), true, TEXT("game=/Script/Engine.GameModeBase"));
				return false;
			}
			const double Elapsed = FPlatformTime::Seconds() - Start;
			if (Elapsed > Timeout)
			{
				Test->AddError(FString::Printf(TEXT("Real travel exceeded hang guard %.1fs (not a performance budget), pre=%d post=%d"), Timeout, PreLoads - BeforePre, PostLoads - BeforePost));
				return true;
			}
			if (PostLoads == BeforePost || !World->HasBegunPlay() || World == PreviousWorld.Get()) return false;
			if (bRendered && (Instance->GetSubsystem<ULimenLevelTransitionSubsystem>()->IsLoadingScreenActive() || MovieFinishes == BeforeFinishes)) return false;
			Test->TestEqual(TEXT("Real PreLoadMap occurs once"), PreLoads - BeforePre, 1);
			Test->TestEqual(TEXT("Real PostLoadMap occurs once"), PostLoads - BeforePost, 1);
			Test->TestEqual(TEXT("Travel reached requested package"), World->GetOutermost()->GetName(), bRestoring ? OriginalMap : Map);
			Test->TestTrue(TEXT("Workload and restoration use the safe engine game mode"),
				World->GetAuthGameMode() && World->GetAuthGameMode()->GetClass() == AGameModeBase::StaticClass());
			Test->TestEqual(TEXT("Old-world actor receives EndPlay exactly once"), Probe->Ends, 1);
			Test->TestTrue(TEXT("Old-world actor ended for level transition"), Probe->Reason == EEndPlayReason::LevelTransition);
			if (bRendered)
			{
				Test->TestEqual(TEXT("Production loading completion forwarded once"), LoadingCompletions - BeforeCompletion, 1);
				Test->TestEqual(TEXT("Real MoviePlayer started once"), MovieStarts - BeforeStarts, 1);
				Test->TestEqual(TEXT("Real MoviePlayer finished once"), MovieFinishes - BeforeFinishes, 1);
				Test->TestTrue(TEXT("Transient visible content reached Slate OnPaint (not a pixel comparison)"), SLimenTravelPaintProbe::PaintCalls.load() > 0);
				Test->TestNull(TEXT("Production backend releases completed loading parameters"), Instance->GetSubsystem<ULimenLevelTransitionSubsystem>()->GetCurrentLoadingScreenParameters());
			}
			CollectGarbage(RF_NoFlags);
			Test->TestFalse(TEXT("Previous real world is collectible after travel"), PreviousWorld.IsValid());
			Test->TestFalse(TEXT("Previous world's actor is collectible after travel"), ActiveSentinel.IsValid());
			Test->AddInfo(FString::Printf(TEXT("phase=%s transition=%d map=%s elapsed_ms=%.3f slate_paints=%d"),
				bRestoring ? TEXT("restore") : TEXT("workload"), Completed, *(bRestoring ? OriginalMap : Map), Elapsed * 1000.0, SLimenTravelPaintProbe::PaintCalls.load()));
			bPending = false;
			if (bRestoring) return true;
			++Completed;
			return false;
		}

	private:
		FAutomationTestBase* Test;
		TWeakObjectPtr<UGameInstance> Instance;
		TWeakObjectPtr<UWorld> PreviousWorld;
		TWeakObjectPtr<ALimenTravelSentinel> ActiveSentinel;
		FString Map, OriginalMap, Failure;
		int32 Transitions, Completed = 0;
		float Timeout;
		bool bRendered, bPending = false, bRestoring = false;
		int32 PreviousPaintCalls;
		double Start = 0.0;
		int32 PreLoads = 0, PostLoads = 0, LoadingCompletions = 0, MovieStarts = 0, MovieFinishes = 0;
		int32 BeforePre = 0, BeforePost = 0, BeforeCompletion = 0, BeforeStarts = 0, BeforeFinishes = 0;
		FDelegateHandle PreHandle, PostHandle, FailureHandle, CompletionHandle, MovieStartedHandle, MovieFinishedHandle, SlateGuardHandle;
		TSharedPtr<FLimenTravelActorProbe> Probe;
		TStrongObjectPtr<ULimenTravelLoadingScreenParameters> Parameters;
		TUniquePtr<FLimenTravelTestAccess> Fixture;
	};

	bool QueueTravel(FAutomationTestBase* Test, int32 DefaultTransitions, bool bRendered)
	{
		UWorld* World = FindGameWorld();
		if (!World)
		{
			Test->AddError(TEXT("Requires standalone -game with a begun-play game world; editor/PIE and commandlet worlds are not travel fixtures."));
			return false;
		}
		if (World->GetNetMode() != NM_Standalone)
		{
			Test->AddError(TEXT("Travel fixture is local-only; start an unconnected standalone game, not a network client/server."));
			return false;
		}
		FString Map = TEXT("/Engine/Maps/Entry");
		FParse::Value(FCommandLine::Get(), TEXT("LimenTravelMap="), Map);
		int32 Transitions = DefaultTransitions;
		FParse::Value(FCommandLine::Get(), TEXT("LimenTravelTransitions="), Transitions);
		float Timeout = 120.f;
		FParse::Value(FCommandLine::Get(), TEXT("LimenTravelTimeoutSeconds="), Timeout);
		if (Transitions <= 0 || !FMath::IsFinite(Timeout) || Timeout <= 0.f || !FPackageName::IsValidLongPackageName(Map) || !FPackageName::DoesPackageExist(Map))
		{
			Test->AddError(TEXT("Requires available /Engine/Maps/Entry (include it when cooking), or -LimenTravelMap=<existing long package name>, and positive -LimenTravelTransitions / -LimenTravelTimeoutSeconds."));
			return false;
		}
		if (!FPackageName::DoesPackageExist(World->GetOutermost()->GetName()))
		{
			Test->AddError(TEXT("Starting game world must have an available package so the test can restore it after travel."));
			return false;
		}
		if (bRendered)
		{
			if (FParse::Param(FCommandLine::Get(), TEXT("nullrhi")) || !FSlateApplication::IsInitialized() || !World->GetGameViewport() || !IsMoviePlayerEnabled())
			{
				Test->AddError(TEXT("Rendered loading-screen fixture requires -game, a real RHI/viewport and enabled MoviePlayer; remove -nullrhi / -NoMoviePlayer. No project assets are required."));
				return false;
			}
			if (!World->GetGameInstance()->GetSubsystem<ULimenLevelTransitionSubsystem>())
			{
				Test->AddError(TEXT("Enable LimenLevelTransitionSubsystem at startup: LimenLoadingScreenSettings.LoadingScreenLiaison must be valid; bDisplayLoadingScreenInEditor=true for editor -game binaries. No map/screen asset configuration is needed."));
				return false;
			}
		}
		Test->AddInfo(FString::Printf(TEXT("map=%s transitions=%d timeout_s=%.1f rendered=%s; baseline-only timings; original map restored"), *Map, Transitions, Timeout, bRendered ? TEXT("true") : TEXT("false")));
		FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FTravelCommand>(Test, World, Map, Transitions, Timeout, bRendered));
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenRealMapTravelTest, "LimenIntegration.Travel.Core.LevelTransitions.RealMapTravel",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FLimenRealMapTravelTest::RunTest(const FString& Parameters)
{
	return LimenTravelTests::QueueTravel(this, 1, false);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenRepeatedMapTravelTest, "LimenIntegration.Travel.Core.LevelTransitions.RepeatedWorldTransitions",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::StressFilter)
bool FLimenRepeatedMapTravelTest::RunTest(const FString& Parameters)
{
	return LimenTravelTests::QueueTravel(this, 32, false);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenRenderedLoadingScreenTest, "LimenIntegration.Rendered.Core.LevelTransitions.TransientLoadingScreenPresentation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLimenRenderedLoadingScreenTest::RunTest(const FString& Parameters)
{
	return LimenTravelTests::QueueTravel(this, 1, true);
}

#endif