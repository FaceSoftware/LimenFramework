// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenObjectiveTestTypes.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"

namespace
{
	struct FObjectiveTestWorld
	{
		/** @brief Isolated game world hosting the test actors. */
		UWorld* World;
		/** @brief Objective instance used by the lifecycle tests. */
		ALimenTestObjective* Objective;
		/** @brief Player controller bound to the objective. */
		APlayerController* Controller;
		/** @brief Pawn bound to the objective. */
		APawn* Pawn;

		/** @brief Creates a minimal world and spawns the objective, controller, and pawn. */
		FObjectiveTestWorld()
		{
			const UWorld::InitializationValues Values = UWorld::InitializationValues()
				.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
				.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			World->InitializeActorsForPlay(FURL());
			Objective = World->SpawnActor<ALimenTestObjective>();
			Controller = World->SpawnActor<APlayerController>();
			Pawn = World->SpawnActor<APawn>();
		}

		/** @brief Destroys the isolated game world. */
		~FObjectiveTestWorld() { World->DestroyWorld(false); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenObjectiveLifecycleTest, "Limen.Objectives.Lifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** @brief Verifies objective start, completion, and repeated-binding lifecycle behavior. */
bool FLimenObjectiveLifecycleTest::RunTest(const FString& Parameters)
{
	FObjectiveTestWorld Context;
	ALimenTestObjective* Objective = Context.Objective;
	Objective->BindToPlayer(nullptr, Context.Pawn);
	TestTrue(TEXT("Null controller cannot start an objective"), Objective->GetData().State == EObjectiveState::NotStarted);
	Objective->BindToPlayer(Context.Controller, nullptr);
	TestTrue(TEXT("Controller without a pawn may start"), Objective->GetData().State == EObjectiveState::InProgress);
	Objective->BindToPlayer(Context.Controller, Context.Pawn);
	TestEqual(TEXT("Repeated bind does not restart"), Objective->StartedCount, 1);
	TestNull(TEXT("Repeated bind preserves original pawn"), Objective->GetBoundPawn());
	Objective->CompleteForTest();
	Objective->CompleteForTest();
	TestTrue(TEXT("Objective completes"), Objective->IsCompleted());
	TestEqual(TEXT("Completion is delivered only once"), Objective->CompletedCount, 1);
	Objective->BindToPlayer(Context.Controller, Context.Pawn);
	TestEqual(TEXT("Completed objective cannot restart without reset"), Objective->StartedCount, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenObjectiveResetTest, "Limen.Objectives.ResetAndReload",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** @brief Verifies authored objective state survives load/reset and can be restarted. */
bool FLimenObjectiveResetTest::RunTest(const FString& Parameters)
{
	FObjectiveTestWorld Context;
	ALimenTestObjective* Objective = Context.Objective;
	TestTrue(TEXT("Objective completes manager initialization"), Objective->HasInitialized());
	const FObjectiveData Initial = Objective->GetData();
	TestEqual(TEXT("Authored identity is initialized"), Initial.UniqueName, FName(TEXT("TestObjective")));
	TestTrue(TEXT("Authored title is initialized"), Initial.Title.EqualTo(FText::FromString(TEXT("Test title"))));
	TestTrue(TEXT("Authored description is initialized"), Initial.Description.EqualTo(FText::FromString(TEXT("Test description"))));
	FObjectiveData Saved = Initial;
	Saved.State = EObjectiveState::Completed;
	Saved.CurrentProgress = 3.f;
	Saved.MaxProgress = 3.f;
	Objective->LoadObjectiveForPlayer(Context.Controller, Context.Pawn, Saved);
	TestTrue(TEXT("Loaded completion is restored"), Objective->IsCompleted());
	TestEqual(TEXT("Loaded progress is restored"), Objective->GetData().CurrentProgress, 3.f);
	Objective->ResetObjective();
	TestTrue(TEXT("Reset returns to not started"), Objective->GetData().State == EObjectiveState::NotStarted);
	TestEqual(TEXT("Reset preserves authored identity"), Objective->GetData().UniqueName, Initial.UniqueName);
	TestTrue(TEXT("Reset preserves authored title"), Objective->GetData().Title.EqualTo(Initial.Title));
	TestTrue(TEXT("Reset preserves authored description"), Objective->GetData().Description.EqualTo(Initial.Description));
	TestEqual(TEXT("Reset clears progress"), Objective->GetData().CurrentProgress, 0.f);
	TestEqual(TEXT("Reset clears loaded maximum"), Objective->GetData().MaxProgress, 0.f);
	TestNull(TEXT("Reset releases controller"), Objective->GetBoundPlayerController());
	TestNull(TEXT("Reset releases pawn"), Objective->GetBoundPawn());
	Objective->BindToPlayer(Context.Controller, Context.Pawn);
	TestEqual(TEXT("Reset objective can start again"), Objective->StartedCount, 1);
	TestEqual(TEXT("Restart retains identity"), Objective->GetData().UniqueName, Initial.UniqueName);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenObjectiveProgressTest, "Limen.Objectives.Progress",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** @brief Verifies progress changes notify the hook and delegate, and that no-op changes stay silent. */
bool FLimenObjectiveProgressTest::RunTest(const FString& Parameters)
{
	FObjectiveTestWorld Context;
	ALimenTestObjective* Objective = Context.Objective;
	ULimenObjectiveTestListener* Listener = NewObject<ULimenObjectiveTestListener>();
	Objective->OnObjectiveUpdated.AddDynamic(Listener, &ULimenObjectiveTestListener::ObjectiveUpdated);

	Objective->SetProgressForTest(2.f, 5.f);
	TestEqual(TEXT("Change invokes the hook"), Objective->DataChangedCount, 1);
	TestEqual(TEXT("Change is broadcast"), Listener->UpdatedCount, 1);
	TestEqual(TEXT("Broadcast carries current progress"), Listener->UpdatedData.CurrentProgress, 2.f);
	TestEqual(TEXT("Broadcast carries maximum progress"), Listener->UpdatedData.MaxProgress, 5.f);

	Objective->SetProgressForTest(2.f, 5.f);
	TestEqual(TEXT("Unchanged values skip the hook"), Objective->DataChangedCount, 1);
	TestEqual(TEXT("Unchanged values are not broadcast"), Listener->UpdatedCount, 1);

	Objective->SetProgressForTest(-1.f, 5.f);
	TestEqual(TEXT("Negative progress is clamped"), Objective->GetData().CurrentProgress, 0.f);
	Objective->SetProgressForTest(-3.f, 5.f);
	TestEqual(TEXT("Values unchanged after clamping skip the hook"), Objective->DataChangedCount, 2);
	TestEqual(TEXT("Values unchanged after clamping are not broadcast"), Listener->UpdatedCount, 2);

	Objective->SetProgressForTest(5.f, 5.f);
	TestFalse(TEXT("Reaching the maximum does not complete the objective"), Objective->IsCompleted());

	Objective->CompleteForTest();
	Objective->SetProgressForTest(1.f, 10.f);
	TestEqual(TEXT("Completed objective keeps current progress"), Objective->GetData().CurrentProgress, 5.f);
	TestEqual(TEXT("Completed objective keeps maximum progress"), Objective->GetData().MaxProgress, 5.f);
	TestEqual(TEXT("Completed objective skips the hook"), Objective->DataChangedCount, 3);
	TestEqual(TEXT("Completed objective is not broadcast"), Listener->UpdatedCount, 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenObjectiveLoadTrackingTest, "Limen.Objectives.LoadThenComplete",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** @brief Verifies loaded objectives are subscribed once, including when the tracked list is reloaded. */
bool FLimenObjectiveLoadTrackingTest::RunTest(const FString& Parameters)
{
	FObjectiveTestWorld Context;
	ALimenTestObjective* Objective = Context.Objective;
	ULimenTestObjectiveComponent* Component = NewObject<ULimenTestObjectiveComponent>(Context.Pawn);
	ULimenObjectiveTestListener* Listener = NewObject<ULimenObjectiveTestListener>();
	Component->OnObjectiveUpdated.AddDynamic(Listener, &ULimenObjectiveTestListener::ComponentObjectiveUpdated);
	Component->OnObjectiveCompleted.AddDynamic(Listener, &ULimenObjectiveTestListener::ComponentObjectiveCompleted);
	Component->OnObjectivesLoaded.AddDynamic(Listener, &ULimenObjectiveTestListener::ComponentObjectivesLoaded);
	Component->OnObjectivesUntracked.AddDynamic(Listener, &ULimenObjectiveTestListener::ComponentObjectiveUntracked);

	Component->LoadObjectives({ Objective, nullptr, Objective });
	TestEqual(TEXT("Nulls and duplicates are skipped"), Component->GetObjectives().Num(), 1);
	Component->LoadObjectives(Component->GetObjectives());
	TestEqual(TEXT("Reloading the tracked list preserves it"), Component->GetObjectives().Num(), 1);
	TestEqual(TEXT("Each load is broadcast"), Listener->LoadedCount, 2);
	TestEqual(TEXT("Replaced entry is reported untracked"), Listener->UntrackedCount, 1);

	Objective->SetProgressForTest(1.f, 2.f);
	TestEqual(TEXT("Loaded objective forwards updates"), Listener->ComponentUpdatedCount, 1);
	Objective->CompleteForTest();
	TestEqual(TEXT("Loaded objective forwards completion"), Listener->ComponentCompletedCount, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenObjectiveUntrackTest, "Limen.Objectives.UntrackThenComplete",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** @brief Verifies untracked objectives are reported once and no longer reach the component. */
bool FLimenObjectiveUntrackTest::RunTest(const FString& Parameters)
{
	FObjectiveTestWorld Context;
	ALimenTestObjective* Objective = Context.Objective;
	ULimenTestObjectiveComponent* Component = NewObject<ULimenTestObjectiveComponent>(Context.Pawn);
	ULimenObjectiveTestListener* Listener = NewObject<ULimenObjectiveTestListener>();
	Component->OnObjectiveUpdated.AddDynamic(Listener, &ULimenObjectiveTestListener::ComponentObjectiveUpdated);
	Component->OnObjectiveCompleted.AddDynamic(Listener, &ULimenObjectiveTestListener::ComponentObjectiveCompleted);
	Component->OnObjectivesUntracked.AddDynamic(Listener, &ULimenObjectiveTestListener::ComponentObjectiveUntracked);

	Component->TrackObjective(Objective);
	Component->UntrackForTest(nullptr);
	Component->UntrackForTest(Objective);
	Component->UntrackForTest(Objective);
	TestEqual(TEXT("Only an actual removal is broadcast"), Listener->UntrackedCount, 1);

	Component->LoadObjectives({ Objective });
	Component->ResetForTest();
	TestEqual(TEXT("Reset empties the tracked list"), Component->GetObjectives().Num(), 0);
	TestEqual(TEXT("Reset reports each objective"), Listener->UntrackedCount, 2);

	Objective->SetProgressForTest(1.f, 2.f);
	Objective->CompleteForTest();
	TestEqual(TEXT("Untracked objective does not forward updates"), Listener->ComponentUpdatedCount, 0);
	TestEqual(TEXT("Untracked objective does not forward completion"), Listener->ComponentCompletedCount, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenObjectiveCompleteOnStartTest, "Limen.Objectives.CompleteOnStart",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** @brief Verifies an objective completing in its start hook is added, and therefore tracked, first. */
bool FLimenObjectiveCompleteOnStartTest::RunTest(const FString& Parameters)
{
	FObjectiveTestWorld Context;
	ALimenTestObjective* Objective = Context.Objective;
	ULimenTestObjectiveComponent* Component = NewObject<ULimenTestObjectiveComponent>(Context.Pawn);
	ULimenObjectiveTestListener* Listener = NewObject<ULimenObjectiveTestListener>();
	Listener->TrackingComponent = Component;
	Objective->OnObjectiveAdded.AddDynamic(Listener, &ULimenObjectiveTestListener::ObjectiveAdded);
	Objective->OnObjectiveCompleted.AddDynamic(Listener, &ULimenObjectiveTestListener::ObjectiveCompleted);
	Component->OnObjectiveCompleted.AddDynamic(Listener, &ULimenObjectiveTestListener::ComponentObjectiveCompleted);

	Objective->bCompleteOnStart = true;
	Objective->BindToPlayer(Context.Controller, Context.Pawn);
	TestTrue(TEXT("Added is delivered before Completed"),
		Listener->Events == TArray<FName>({ TEXT("Added"), TEXT("Completed") }));
	TestTrue(TEXT("Added carries the in-progress state"), Listener->AddedState == EObjectiveState::InProgress);
	TestEqual(TEXT("Component forwards the completion"), Listener->ComponentCompletedCount, 1);
	return true;
}

#endif