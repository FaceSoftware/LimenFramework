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

#endif