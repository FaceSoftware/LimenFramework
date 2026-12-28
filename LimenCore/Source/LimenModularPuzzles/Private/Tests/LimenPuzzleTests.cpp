// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenPuzzleTestTypes.h"
#include "Components/LimenPuzzleElementComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"

namespace
{
	/** @brief Owns an isolated world containing puzzle elements, a definition, and its controller. */
	struct FPuzzleTestWorld
	{
		/** @brief Isolated game world hosting the fixture actors. */
		UWorld* World;
		/** @brief Controller under test. */
		ULimenTestPuzzleController* Controller;
		/** @brief First puzzle element, identified as A. */
		ULimenPuzzleElementComponent* A;
		/** @brief Second puzzle element, identified as B. */
		ULimenPuzzleElementComponent* B;
		/** @brief Puzzle graph and element configuration used by the controller. */
		UPuzzleDefinition* Definition;

		/** @brief Creates a puzzle fixture with optional shared element ownership and nested graph nodes. */
		FPuzzleTestWorld(bool bSharedOwner, bool bNestedGraph)
		{
			const UWorld::InitializationValues Values = UWorld::InitializationValues()
				.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
				.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			AActor* FirstOwner = World->SpawnActor<AActor>();
			AActor* SecondOwner = bSharedOwner ? FirstOwner : World->SpawnActor<AActor>();
			A = NewObject<ULimenPuzzleElementComponent>(FirstOwner);
			FirstOwner->AddInstanceComponent(A);
			A->SetElementId(TEXT("A"));
			A->RegisterComponent();
			B = NewObject<ULimenPuzzleElementComponent>(SecondOwner);
			SecondOwner->AddInstanceComponent(B);
			B->SetElementId(TEXT("B"));
			B->RegisterComponent();
			AActor* ControllerOwner = World->SpawnActor<AActor>();
			Controller = NewObject<ULimenTestPuzzleController>(ControllerOwner);
			ControllerOwner->AddInstanceComponent(Controller);
			Controller->RegisterComponent();
			Definition = NewObject<UPuzzleDefinition>(Controller);
			Definition->PuzzleElementIds = { TEXT("A"), TEXT("B") };
			Definition->OutputId = TEXT("A");
			if (bNestedGraph)
			{
				FPuzzleConditionNode Inner;
				Inner.NodeId = TEXT("Inner");
				Inner.Operator = EPuzzleOp::Or;
				Inner.InputIDs = { TEXT("A"), TEXT("B") };
				FPuzzleConditionNode Output;
				Output.NodeId = TEXT("Output");
				Output.InputIDs = { TEXT("Inner"), TEXT("A"), TEXT("B") };
				Definition->Graph = { Inner, Output };
				Definition->OutputId = Output.NodeId;
			}
			Controller->Configure(Definition);
			Controller->OnPuzzleStateChanged.AddDynamic(Controller, &ULimenTestPuzzleController::RecordState);
			Controller->BeginPlay();
		}

		/** @brief Ends controller play and destroys the fixture world. */
		~FPuzzleTestWorld()
		{
			if (Controller->HasBegunPlay()) Controller->EndPlay(EEndPlayReason::Destroyed);
			World->DestroyWorld(false);
		}
	};
}

/** @brief Verifies nested graph evaluation, completion normalization, and change notifications. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenPuzzleGraphProgressTest, "Limen.Puzzles.GraphProgress",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** @brief Runs graph-progress and solved-state notification assertions. */
bool FLimenPuzzleGraphProgressTest::RunTest(const FString& Parameters)
{
	FPuzzleTestWorld Context(false, true);
	TestEqual(TEXT("Inactive graph has zero completion"), Context.Controller->GetCompletionNormalized(), 0.f);
	Context.A->Activate();
	TestEqual(TEXT("Graph nodes do not inflate partial completion"), Context.Controller->GetCompletionNormalized(), 0.5f);
	TestFalse(TEXT("AND output waits for both elements"), Context.Controller->bLastSolved);
	Context.B->Activate();
	TestEqual(TEXT("Full completion stays normalized"), Context.Controller->GetCompletionNormalized(), 1.f);
	TestTrue(TEXT("Nested graph solves"), Context.Controller->bLastSolved);
	Context.Controller->RecomputeForTest();
	TestEqual(TEXT("Unchanged solution broadcasts only once"), Context.Controller->StateChangeCount, 1);
	Context.A->Deactivate();
	TestFalse(TEXT("Graph can become unsolved"), Context.Controller->bLastSolved);
	TestEqual(TEXT("Unsolve broadcasts once"), Context.Controller->StateChangeCount, 2);
	return true;
}

/** @brief Verifies binding multiple elements on one actor and excludes destroyed elements from progress. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenPuzzleBindingTest, "Limen.Puzzles.MultipleElementsAndUnusedInputs",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** @brief Runs element binding and completion-count assertions. */
bool FLimenPuzzleBindingTest::RunTest(const FString& Parameters)
{
	FPuzzleTestWorld Context(true, false);
	Context.B->Activate();
	TestEqual(TEXT("All matching components on one actor count, including unused graph inputs"),
		Context.Controller->GetCompletionNormalized(), 0.5f);
	TestFalse(TEXT("Unused active input does not solve output A"), Context.Controller->bLastSolved);
	Context.A->Activate();
	TestEqual(TEXT("Both active elements count"), Context.Controller->GetCompletionNormalized(), 1.f);
	TestTrue(TEXT("Output A solves independently"), Context.Controller->bLastSolved);
	Context.B->DestroyComponent();
	TestEqual(TEXT("Destroyed elements do not dilute completion"), Context.Controller->GetCompletionNormalized(), 1.f);
	Context.Controller->EndPlay(EEndPlayReason::Destroyed);
	TestEqual(TEXT("Teardown clears completion"), Context.Controller->GetCompletionNormalized(), 0.f);
	return true;
}

/** @brief Measures puzzle recomputation cost across graph sizes and fan-in shapes. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenPuzzleScalingTest, "LimenPerformance.Core.Puzzles.RecomputationScaling",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter)

/** @brief Runs recomputation and state-toggle measurements over several graph sizes. */
bool FLimenPuzzleScalingTest::RunTest(const FString& Parameters)
{
	constexpr int32 RecomputationCount = 200;
	constexpr int32 TogglePairs = 50;
	for (int32 ElementCount : {16, 128, 512})
	{
		for (bool bBalanced : {false, true})
		{
			FPuzzleTestWorld Context(false, false);
			Context.Controller->EndPlay(EEndPlayReason::Destroyed);
			Context.Definition->PuzzleElementIds.Reset();
			Context.Definition->Graph.Reset();
			TArray<ULimenPuzzleElementComponent*> Elements;
			TArray<FName> Inputs;
			for (int32 Index = 0; Index < ElementCount; ++Index)
			{
				AActor* Owner = Context.World->SpawnActor<AActor>();
				auto* Element = NewObject<ULimenPuzzleElementComponent>(Owner);
				Owner->AddInstanceComponent(Element);
				const FName Id(*FString::Printf(TEXT("Element%d"), Index));
				Element->SetElementId(Id);
				Element->RegisterComponent();
				Element->Activate();
				Elements.Add(Element);
				Inputs.Add(Id);
				Context.Definition->PuzzleElementIds.Add(Id);
			}
			int32 NodeCount = 0;
			do
			{
				TArray<FName> NextInputs;
				const int32 FanIn = bBalanced ? 4 : ElementCount;
				for (int32 First = 0; First < Inputs.Num(); First += FanIn)
				{
					FPuzzleConditionNode Node;
					Node.NodeId = FName(*FString::Printf(TEXT("Node%d"), NodeCount++));
					Node.Operator = EPuzzleOp::And;
					for (int32 Index = First; Index < FMath::Min(First + FanIn, Inputs.Num()); ++Index) Node.InputIDs.Add(Inputs[Index]);
					NextInputs.Add(Node.NodeId);
					Context.Definition->Graph.Add(MoveTemp(Node));
				}
				Inputs = MoveTemp(NextInputs);
			} while (Inputs.Num() > 1);
			Context.Definition->OutputId = Inputs[0];
			Context.Controller->StateChangeCount = 0;
			Context.Controller->BeginPlay();
			TestTrue(TEXT("All-active authored graph solves"), Context.Controller->bLastSolved);
			TestEqual(TEXT("All elements contribute to completion"), Context.Controller->GetCompletionNormalized(), 1.f);
			const int32 InitialEvents = Context.Controller->StateChangeCount;
			const double Start = FPlatformTime::Seconds();
			for (int32 Index = 0; Index < RecomputationCount; ++Index) Context.Controller->RecomputeForTest();
			const double RecomputeSeconds = FPlatformTime::Seconds() - Start;
			TestEqual(TEXT("Unchanged recomputations do not rebroadcast"), Context.Controller->StateChangeCount, InitialEvents);
			const double ToggleStart = FPlatformTime::Seconds();
			for (int32 Index = 0; Index < TogglePairs; ++Index)
			{
				Elements.Last()->Deactivate();
				TestFalse(TEXT("Last input invalidates cached solution"), Context.Controller->bLastSolved);
				Elements.Last()->Activate();
				TestTrue(TEXT("Restored input solves again"), Context.Controller->bLastSolved);
			}
			const double ToggleSeconds = FPlatformTime::Seconds() - ToggleStart;
			TestEqual(TEXT("Each real state change broadcasts once"), Context.Controller->StateChangeCount - InitialEvents, TogglePairs * 2);
			AddInfo(FString::Printf(TEXT("topology=%s elements=%d nodes=%d recomputations=%d recompute_ms=%.3f us/recompute=%.3f toggle_pairs=%d toggle_and_assert_ms=%.3f; setup/teardown excluded"),
				bBalanced ? TEXT("balanced_fanin4") : TEXT("wide"), ElementCount, NodeCount, RecomputationCount,
				RecomputeSeconds * 1000.0, RecomputeSeconds * 1000000.0 / RecomputationCount, TogglePairs, ToggleSeconds * 1000.0));
		}
	}
	return true;
}

#endif