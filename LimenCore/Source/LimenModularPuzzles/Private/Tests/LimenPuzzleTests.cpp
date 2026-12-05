// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenPuzzleTestTypes.h"
#include "Components/LimenPuzzleElementComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"

namespace
{
	struct FPuzzleTestWorld
	{
		UWorld* World;
		ULimenTestPuzzleController* Controller;
		ULimenPuzzleElementComponent* A;
		ULimenPuzzleElementComponent* B;
		UPuzzleDefinition* Definition;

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

		~FPuzzleTestWorld()
		{
			if (Controller->HasBegunPlay()) Controller->EndPlay(EEndPlayReason::Destroyed);
			World->DestroyWorld(false);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenPuzzleGraphProgressTest, "Limen.Puzzles.GraphProgress",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenPuzzleBindingTest, "Limen.Puzzles.MultipleElementsAndUnusedInputs",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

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

#endif