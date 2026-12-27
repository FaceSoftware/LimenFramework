// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SceneComponent.h"

#include "Tests/LimenCinematicRuntimeTestTypes.h"
#include "Components/BoxComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "Misc/AutomationTest.h"
#include "MovieScene.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"

namespace
{
	/** @brief Owns a minimal game world and helpers for advancing cinematic runtime tests. */
	struct FCinematicRuntimeWorld
	{
		/** @brief Preserves the global frame counter while this test world exists. */
		TGuardValue<uint64> FrameScope{GFrameCounter, GFrameCounter};
		/** @brief Game world used by the runtime fixture. */
		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
		/** @brief Registers and initializes the test world and advances its timer manager. */
		FCinematicRuntimeWorld()
		{
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			Advance(0.f);
		}
		/** @brief Destroys the fixture world and its engine world context. */
		~FCinematicRuntimeWorld() { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); }
		/** @brief Advances the frame counter and ticks the world's timer manager by the given seconds. */
		void Advance(float Seconds) { ++GFrameCounter; World->GetTimerManager().Tick(Seconds); }
		/** @brief Creates an initialized transient sequence with a short playback range. */
		ULevelSequence* MakeSequence()
		{
			auto* Sequence = NewObject<ULevelSequence>(World);
			Sequence->Initialize();
			Sequence->GetMovieScene()->SetPlaybackRange(0, 24000);
			return Sequence;
		}
		/** @brief Counts sequence actors currently present in the fixture world. */
		int32 SequenceActors() const
		{
			int32 Count = 0;
			for (TActorIterator<ALevelSequenceActor> It(World); It; ++It) { ++Count; }
			return Count;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenCinematicInputTest, "Limen.Core.Cinematics.InputRestorationAndCancellation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLimenCinematicInputTest::RunTest(const FString& Parameters)
{
	FCinematicRuntimeWorld Fixture;
	auto* Controller = Fixture.World->SpawnActor<APlayerController>();
	Controller->SetAsLocalPlayerController();
	TestTrue(TEXT("Headless controller is locally controlled"), Controller->IsLocalPlayerController());
	auto* Pawn = Fixture.World->SpawnActor<ALimenCinematicRuntimePawn>();
	Controller->Possess(Pawn);
	TestTrue(TEXT("Controller possesses test pawn"), Controller->GetPawn() == Pawn);
	Controller->SetViewTarget(Pawn);
	auto* Cinematic = Fixture.World->SpawnActor<ALimenCinematicRuntimeActor>();
	Cinematic->DispatchBeginPlay();
	Cinematic->StartCinematic(Controller);
	TestTrue(TEXT("Started cinematic"), Cinematic->IsCinematicPlaying());
	TestEqual(TEXT("Input disabled once"), Pawn->Disables, 1);
	TestTrue(TEXT("Cinematic ignores movement input"), Controller->IsMoveInputIgnored());
	TestTrue(TEXT("Cinematic ignores look input"), Controller->IsLookInputIgnored());
	Cinematic->StopCinematic();
	TestEqual(TEXT("Stop restores input"), Pawn->Enables, 1);
	TestEqual(TEXT("Stop does not disable input again"), Pawn->Disables, 1);
	TestFalse(TEXT("Stop restores movement input"), Controller->IsMoveInputIgnored());
	TestFalse(TEXT("Stop restores look input"), Controller->IsLookInputIgnored());
	TestEqual(TEXT("Original view restored"), Controller->GetViewTarget(), static_cast<AActor*>(Pawn));
	TestFalse(TEXT("Stopped state"), Cinematic->IsCinematicPlaying());
	Cinematic->StopCinematic();
	Cinematic->CancelCinematic();
	TestEqual(TEXT("Idle stop/cancel are idempotent"), Pawn->Enables, 1);
	Cinematic->StartCinematic(nullptr);
	TestFalse(TEXT("Null controller rejected"), Cinematic->IsCinematicPlaying());
	Cinematic->SetDelays(0.2f, 0.f);
	Cinematic->StartCinematic(Controller);
	Cinematic->CancelCinematic();
	Fixture.Advance(0.3f);
	TestEqual(TEXT("Cancel removes delayed start"), Cinematic->Starts, 1);
	TestEqual(TEXT("Cancel restores view"), Controller->GetViewTarget(), static_cast<AActor*>(Pawn));
	TestFalse(TEXT("Cancel restores movement input"), Controller->IsMoveInputIgnored());
	TestFalse(TEXT("Cancel restores look input"), Controller->IsLookInputIgnored());
	Cinematic->SetDelays(0.f, 0.2f);
	Cinematic->StartCinematic(Controller);
	Cinematic->StopCinematic();
	Fixture.Advance(0.1f);
	TestTrue(TEXT("Exit blend remains active until elapsed"), Cinematic->IsCinematicPlaying());
	Fixture.Advance(0.11f);
	TestFalse(TEXT("Exit blend finishes"), Cinematic->IsCinematicPlaying());
	TestEqual(TEXT("Delayed exit restores input"), Pawn->Enables, 3);
	TestFalse(TEXT("Delayed exit restores movement input"), Controller->IsMoveInputIgnored());
	TestFalse(TEXT("Delayed exit restores look input"), Controller->IsLookInputIgnored());
	Cinematic->SetDelays(0.2f, 0.f);
	Cinematic->StartCinematic(Controller);
	Cinematic->Destroy();
	Fixture.Advance(0.3f);
	TestEqual(TEXT("Destroyed actor never receives delayed start"), Cinematic->Starts, 2);
	TestEqual(TEXT("Teardown restores view"), Controller->GetViewTarget(), static_cast<AActor*>(Pawn));
	TestFalse(TEXT("Teardown restores movement input"), Controller->IsMoveInputIgnored());
	TestFalse(TEXT("Teardown restores look input"), Controller->IsLookInputIgnored());
	auto* NegativeExit = Fixture.World->SpawnActor<ALimenCinematicRuntimeActor>();
	NegativeExit->DispatchBeginPlay();
	NegativeExit->SetDelays(0.f, -1.f);
	NegativeExit->StartCinematic(Controller);
	NegativeExit->StopCinematic();
	TestFalse(TEXT("Negative exit blend stops immediately"), NegativeExit->IsCinematicPlaying());
	TestEqual(TEXT("Negative exit blend restores view"), Controller->GetViewTarget(), static_cast<AActor*>(Pawn));
	TestFalse(TEXT("Negative exit blend restores movement input"), Controller->IsMoveInputIgnored());
	TestFalse(TEXT("Negative exit blend restores look input"), Controller->IsLookInputIgnored());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSequenceTriggerTest, "Limen.Core.Cinematics.TriggerMissingAssetAndLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLimenSequenceTriggerTest::RunTest(const FString& Parameters)
{
	FCinematicRuntimeWorld Fixture;
	auto* Trigger = Fixture.World->SpawnActor<ALimenSequenceRuntimeTrigger>();
	Trigger->Configure(nullptr);
	Trigger->OnTriggered.AddDynamic(Trigger, &ALimenSequenceRuntimeTrigger::RecordTrigger);
	auto* Box = Trigger->GetBox();
	auto* Other = Fixture.World->SpawnActor<AActor>();
	auto Overlap = [&] { Box->OnComponentBeginOverlap.Broadcast(Box, Other, nullptr, 0, false, FHitResult()); };
	Overlap();
	TestEqual(TEXT("No subscription before begin play"), Trigger->Triggers, 0);
	Trigger->DispatchBeginPlay();
	Overlap();
	TestEqual(TEXT("Missing sequence does not consume trigger"), Trigger->Triggers, 0);
	TestTrue(TEXT("Missing sequence leaves trigger available"), Trigger->IsEnabled());
	Trigger->Configure(Fixture.MakeSequence());
	Trigger->SetTriggerEnabled(false);
	Overlap();
	TestEqual(TEXT("Disabled trigger ignores even queued overlaps"), Trigger->Triggers, 0);
	Trigger->SetTriggerEnabled(true);
	{
		const bool bWasTearingDown = Fixture.World->bIsTearingDown;
		Fixture.World->bIsTearingDown = true;
		Overlap();
		Fixture.World->bIsTearingDown = bWasTearingDown;
	}
	TestEqual(TEXT("Teardown rejects creation without broadcasting"), Trigger->Triggers, 0);
	Overlap();
	TestEqual(TEXT("Loaded sequence broadcasts exactly once"), Trigger->Triggers, 1);
	TestEqual(TEXT("Owns exactly one sequence actor"), Fixture.SequenceActors(), 1);
	Overlap();
	TestEqual(TEXT("Single-use trigger rejects repeated overlap"), Trigger->Triggers, 1);
	Trigger->Finish();
	TestEqual(TEXT("Finish destroys owned sequence actor"), Fixture.SequenceActors(), 0);
	Trigger->SetTriggerEnabled(true);
	Overlap();
	TestEqual(TEXT("Explicit re-enable permits replay"), Trigger->Triggers, 2);
	Trigger->Destroy();
	TestFalse(TEXT("Teardown detaches overlap delegate"), Box->OnComponentBeginOverlap.IsBound());
	TestEqual(TEXT("Teardown destroys owned sequence actor"), Fixture.SequenceActors(), 0);
	Overlap();
	TestEqual(TEXT("No callback after teardown"), Trigger->Triggers, 2);
	auto* Restored = Fixture.World->SpawnActor<ALimenSequenceRuntimeTrigger>();
	Restored->Configure(Fixture.MakeSequence(), true);
	auto* WasTriggered = FindFProperty<FBoolProperty>(ALimenLevelSequenceTrigger::StaticClass(), TEXT("bWasTriggered"));
	if (!TestNotNull(TEXT("Saved trigger flag exists"), WasTriggered)) { return false; }
	WasTriggered->SetPropertyValue_InContainer(Restored, true);
	Restored->PostDataLoaded();
	Restored->DispatchBeginPlay();
	TestFalse(TEXT("Data loaded before begin play keeps used trigger disabled"), Restored->IsEnabled());
	TestEqual(TEXT("Used trigger does not recreate its sequence"), Fixture.SequenceActors(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDynamicSequenceTest, "Limen.Core.Cinematics.DynamicMissingAssetPendingStopAndTeardown",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLimenDynamicSequenceTest::RunTest(const FString& Parameters)
{
	auto* Detached = NewObject<ULimenSequenceRuntimeComponent>();
	Detached->Activate(true);
	TestNull(TEXT("Detached activation is safe"), Detached->GetSequencePlayer());
	FCinematicRuntimeWorld Fixture;
	auto* Owner = Fixture.World->SpawnActor<AActor>();
	auto* Component = NewObject<ULimenSequenceRuntimeComponent>(Owner);
	Component->bAutoActivate = false;
	Owner->AddInstanceComponent(Component);
	Component->RegisterComponent();
	Owner->DispatchBeginPlay();
	Component->Activate(true);
	TestNull(TEXT("Empty asset creates no player"), Component->GetSequencePlayer());
	auto* WrongType = NewObject<USceneComponent>(Fixture.World);
	Component->SetAsset(TSoftObjectPtr<ULevelSequence>(FSoftObjectPath(WrongType)));
	Component->Activate(true);
	TestNull(TEXT("Failed typed load creates no player"), Component->GetSequencePlayer());
	TestEqual(TEXT("Failed load spawns no sequence actors"), Fixture.SequenceActors(), 0);
	Component->SetAsset(Fixture.MakeSequence());
	Component->Activate(true);
	auto* Player = Component->GetSequencePlayer();
	if (!TestNotNull(TEXT("Valid asset creates a real player"), Player)) { return false; }
	Component->PlaySequence();
	Component->StopSequence();
	Fixture.Advance(0.1f);
	TestEqual(TEXT("Stop cancels queued playback"), Component->Starts, 0);
	Component->PlaySequence();
	Fixture.Advance(0.1f);
	TestEqual(TEXT("Next tick begins playback once"), Component->Starts, 1);
	TestTrue(TEXT("Playback state reflects player"), Component->IsPlaying());
	Component->Deactivate();
	TestFalse(TEXT("Deactivation clears playing state"), Component->IsPlaying());
	TestNull(TEXT("Deactivation releases player"), Component->GetSequencePlayer());
	TestFalse(TEXT("Deactivation detaches player delegate"), Player->OnPlay.IsAlreadyBound(Component, &ULimenSequenceRuntimeComponent::SequencePlay));
	TestEqual(TEXT("Deactivation destroys actor"), Fixture.SequenceActors(), 0);
	Component->Activate(true);
	Component->PlaySequence();
	Owner->Destroy();
	Fixture.Advance(0.1f);
	TestEqual(TEXT("No delayed playback after EndPlay"), Component->Starts, 1);
	TestNull(TEXT("EndPlay releases player"), Component->GetSequencePlayer());
	TestEqual(TEXT("EndPlay destroys actor"), Fixture.SequenceActors(), 0);
	return true;
}

#endif