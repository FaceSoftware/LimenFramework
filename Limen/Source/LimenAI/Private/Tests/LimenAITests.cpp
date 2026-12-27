// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Misc/EngineVersionComparison.h"
#include "AIController.h"
#include "AISystem.h"
#include "AISenses/LimenAISense_Exposure.h"
#include "AISenses/LimenAISenseEvent_Exposure.h"
#include "BTService/BTService_GetActorLocation.h"
#include "BTTasks/ChasePlayer.h"
#include "BTTasks/FindClosestDoor.h"
#include "BTTasks/MoveAwayFromActor.h"
#include "BTTasks/OpenDoor.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "Engine/Engine.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Perception/AIPerceptionSystem.h"
#include "Perception/AISenseEvent_Hearing.h"
#include <limits>

#if UE_VERSION_OLDER_THAN(5, 5, 0)
#define LIMEN_AI_TEST_CONTEXT_MASK EAutomationTestFlags::ApplicationContextMask
#else
#define LIMEN_AI_TEST_CONTEXT_MASK EAutomationTestFlags_ApplicationContextMask
#endif

struct FLimenAITestAccess
{
	static int32 Pending(const ULimenAISense_Exposure* Sense) { return Sense->RegisteredEvents.Num(); }
	static float Update(ULimenAISense_Exposure* Sense) { return Sense->Update(); }
	static void Configure(UBTService_GetActorLocation* Service)
	{
		Service->Target.SelectedKeyName = TEXT("Target");
		Service->OutLocation.SelectedKeyName = TEXT("Location");
		Service->bTickIntervals = false;
	}
	static void Configure(UMoveAwayFromActor* Task) { Task->TargetActor.SelectedKeyName = TEXT("Target"); }
	static void Configure(UOpenDoor* Task) { Task->DoorActor.SelectedKeyName = TEXT("Target"); }
};

namespace LimenAITests
{
	struct FWorld
	{
		UWorld* World = nullptr;
		FWorld()
		{
			const UWorld::InitializationValues Values = UWorld::InitializationValues()
				.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
				.CreateNavigation(false).CreateAISystem(true).ShouldSimulatePhysics(false).SetTransactional(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			if (GEngine && World)
			{
				GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			}
		}
		~FWorld()
		{
			if (World)
			{
				World->DestroyWorld(false);
				if (GEngine) { GEngine->DestroyWorldContext(World); }
			}
		}
	};

	UBlackboardComponent* MakeBlackboard(UBehaviorTreeComponent* Tree)
	{
		auto* Data = NewObject<UBlackboardData>(Tree);
		FBlackboardEntry Target;
		Target.EntryName = TEXT("Target");
		Target.KeyType = NewObject<UBlackboardKeyType_Object>(Data);
		Data->Keys.Add(Target);
		FBlackboardEntry Location;
		Location.EntryName = TEXT("Location");
		Location.KeyType = NewObject<UBlackboardKeyType_Vector>(Data);
		Data->Keys.Add(Location);
		UBlackboardComponent* Blackboard = nullptr;
		if (auto* Controller = Cast<AAIController>(Tree->GetOwner()))
		{
			if (!Controller->UseBlackboard(Data, Blackboard)) { return nullptr; }
		}
		else
		{
			Blackboard = NewObject<UBlackboardComponent>(Tree->GetOwner());
			Blackboard->RegisterComponent();
			if (!Blackboard->InitializeBlackboard(*Data)) { return nullptr; }
		}
		Tree->CacheBlackboardComponent(Blackboard);
		Blackboard->CacheBrainComponent(*Tree);
		return Blackboard;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenExposureValidityTest, "Limen.AI.Exposure.EventValidity",
	LIMEN_AI_TEST_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

bool FLimenExposureValidityTest::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("Default event is invalid"), FExposureSenseEvent().IsValid());
	TestTrue(TEXT("Origin and zero magnitude are valid"), FExposureSenseEvent(FVector::ZeroVector, 0.f).IsValid());
	TestFalse(TEXT("Invalid location sentinel is rejected"), FExposureSenseEvent(FAISystem::InvalidLocation, 1.f).IsValid());
	TestFalse(TEXT("Invalid magnitude sentinel is rejected"), FExposureSenseEvent(FVector::ZeroVector, FAISystem::InvalidRange).IsValid());
	const float NaN = std::numeric_limits<float>::quiet_NaN();
	const float Infinity = std::numeric_limits<float>::infinity();
	TestFalse(TEXT("NaN magnitude is rejected"), FExposureSenseEvent(FVector::ZeroVector, NaN).IsValid());
	TestFalse(TEXT("Infinite magnitude is rejected"), FExposureSenseEvent(FVector::ZeroVector, Infinity).IsValid());
	FExposureSenseEvent BadLocation(FVector::ZeroVector, 1.f);
	BadLocation.EventLocation.X = NaN;
	TestFalse(TEXT("NaN coordinate is rejected"), BadLocation.IsValid());
	BadLocation.EventLocation.X = Infinity;
	TestFalse(TEXT("Infinite coordinate is rejected"), BadLocation.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenExposureLifecycleTest, "Limen.AI.Exposure.EventLifecycle",
	LIMEN_AI_TEST_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenExposureLifecycleTest::RunTest(const FString& Parameters)
{
	auto* Sense = NewObject<ULimenAISense_Exposure>();
	Sense->RegisterEvent(FExposureSenseEvent());
	TestEqual(TEXT("Invalid event is not queued"), FLimenAITestAccess::Pending(Sense), 0);
	Sense->RegisterEvent(FExposureSenseEvent(FVector::ZeroVector, 1.f));
	TestEqual(TEXT("Valid event schedules an update"), FLimenAITestAccess::Pending(Sense), 1);
	TestEqual(TEXT("Worldless update suspends safely"), FLimenAITestAccess::Update(Sense), UAISense::SuspendNextUpdate);
	TestEqual(TEXT("Update releases queued events even without a world"), FLimenAITestAccess::Pending(Sense), 0);
	Sense->RegisterWrappedEvent(*NewObject<UAISenseEvent_Hearing>());
	TestEqual(TEXT("Unrelated wrapped event is ignored"), FLimenAITestAccess::Pending(Sense), 0);
	Sense->RegisterWrappedEvent(*NewObject<ULimenAISenseEvent_Exposure>());
	TestEqual(TEXT("Default invalid wrapper is ignored"), FLimenAITestAccess::Pending(Sense), 0);
	for (int32 Index = 0; Index < 32; ++Index)
	{
		Sense->RegisterEvent(FExposureSenseEvent(FVector(Index, 0, 0), 1.f));
		FLimenAITestAccess::Update(Sense);
	}
	TestEqual(TEXT("Repeated update cycles do not retain event history"), FLimenAITestAccess::Pending(Sense), 0);
	ULimenAISense_Exposure::ReportCustomEvent(nullptr, FVector::ZeroVector, 1.f);
	LimenAITests::FWorld Local;
	if (!TestNotNull(TEXT("Isolated perception world"), Local.World)) { return false; }
	auto* AISystem = UAISystem::GetCurrentSafe(Local.World);
	if (!TestNotNull(TEXT("World owns an initialized AI system"), AISystem)) { return false; }
	auto* System = AISystem->GetPerceptionSystem();
	if (!TestNotNull(TEXT("AI system owns the perception subsystem"), System)) { return false; }
	auto* WorldSense = NewObject<ULimenAISense_Exposure>(System);
	if (!TestEqual(TEXT("Sense resolves its own isolated world"), WorldSense->GetWorld(), Local.World)) { return false; }
	WorldSense->RegisterEvent(FExposureSenseEvent(FVector::ZeroVector, 1.f));
	TestEqual(TEXT("World with no listeners suspends safely"), FLimenAITestAccess::Update(WorldSense), UAISense::SuspendNextUpdate);
	TestEqual(TEXT("World update releases queued events"), FLimenAITestAccess::Pending(WorldSense), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAINodeMissingContextTest, "Limen.AI.BehaviorTree.MissingContext",
	LIMEN_AI_TEST_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenAINodeMissingContextTest::RunTest(const FString& Parameters)
{
	auto* Tree = NewObject<UBehaviorTreeComponent>();
	UBTTaskNode* Tasks[] = { NewObject<UChasePlayer>(), NewObject<UFindClosestDoor>(), NewObject<UMoveAwayFromActor>(), NewObject<UOpenDoor>() };
	for (UBTTaskNode* Task : Tasks)
	{
		TestEqual(*FString::Printf(TEXT("%s rejects a missing controller"), *Task->GetClass()->GetName()), Task->ExecuteTask(*Tree, nullptr), EBTNodeResult::Failed);
	}
	auto* Service = NewObject<UBTService_GetActorLocation>();
	FLimenAITestAccess::Configure(Service);
	Service->TickNode(*Tree, nullptr, 0.f);
	auto* EmptyBlackboard = NewObject<UBlackboardComponent>();
	Tree->CacheBlackboardComponent(EmptyBlackboard);
	Service->TickNode(*Tree, nullptr, 0.f);
	TestNull(TEXT("Uninitialized blackboard remains uninitialized"), EmptyBlackboard->GetBlackboardAsset());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAILocationLifecycleTest, "Limen.AI.BehaviorTree.LocationLifecycle",
	LIMEN_AI_TEST_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenAILocationLifecycleTest::RunTest(const FString& Parameters)
{
	LimenAITests::FWorld Local;
	LimenAITests::FWorld Foreign;
	if (!TestNotNull(TEXT("Local world"), Local.World) || !TestNotNull(TEXT("Foreign world"), Foreign.World)) { return false; }
	if (!TestNotNull(TEXT("Local world AI system"), UAISystem::GetCurrentSafe(Local.World))
		|| !TestNotNull(TEXT("Foreign world AI system"), UAISystem::GetCurrentSafe(Foreign.World))) { return false; }
	auto* Owner = Local.World->SpawnActor<AActor>();
	auto* Target = Local.World->SpawnActor<ATargetPoint>();
	auto* ForeignTarget = Foreign.World->SpawnActor<ATargetPoint>();
	if (!TestNotNull(TEXT("Owner"), Owner) || !TestNotNull(TEXT("Target"), Target) || !TestNotNull(TEXT("Foreign target"), ForeignTarget)) { return false; }
	auto* Tree = NewObject<UBehaviorTreeComponent>(Owner);
	Tree->RegisterComponent();
	auto* Blackboard = LimenAITests::MakeBlackboard(Tree);
	if (!TestNotNull(TEXT("Initialized blackboard"), Blackboard)) { return false; }
	TestTrue(TEXT("Tree caches the initialized fixture blackboard"), Tree->GetBlackboardComponent() == Blackboard);
	TestEqual(TEXT("Actor-owned tree cannot find a door without an AI controller"), NewObject<UFindClosestDoor>()->ExecuteTask(*Tree, nullptr), EBTNodeResult::Failed);
	TestEqual(TEXT("Actor-owned tree cannot move without an AI controller"), NewObject<UMoveAwayFromActor>()->ExecuteTask(*Tree, nullptr), EBTNodeResult::Failed);
	auto* Service = NewObject<UBTService_GetActorLocation>();
	FLimenAITestAccess::Configure(Service);
	if (!TestTrue(TEXT("Target fixture can move"), Target->SetActorLocation(FVector(125, -60, 32)))) { return false; }
	Blackboard->SetValueAsObject(TEXT("Target"), Target);
	Service->TickNode(*Tree, nullptr, 0.f);
	TestEqual(TEXT("Template service uses the owning tree's world"), Blackboard->GetValueAsVector(TEXT("Location")), Target->GetActorLocation());
	if (!TestTrue(TEXT("Target fixture moves again"), Target->SetActorLocation(FVector(-40, 88, 16)))) { return false; }
	Service->TickNode(*Tree, nullptr, 0.f);
	TestEqual(TEXT("Moving target updates output"), Blackboard->GetValueAsVector(TEXT("Location")), Target->GetActorLocation());
	Blackboard->ClearValue(TEXT("Target"));
	Service->TickNode(*Tree, nullptr, 0.f);
	TestFalse(TEXT("Cleared target invalidates stale output"), Blackboard->IsVectorValueSet(TEXT("Location")));
	Blackboard->SetValueAsObject(TEXT("Target"), NewObject<UBlackboardData>(Blackboard));
	Service->TickNode(*Tree, nullptr, 0.f);
	TestFalse(TEXT("Non-actor target leaves output invalid"), Blackboard->IsVectorValueSet(TEXT("Location")));
	Blackboard->SetValueAsObject(TEXT("Target"), ForeignTarget);
	Service->TickNode(*Tree, nullptr, 0.f);
	TestFalse(TEXT("Cross-world target is rejected"), Blackboard->IsVectorValueSet(TEXT("Location")));
	Blackboard->SetValueAsObject(TEXT("Target"), Target);
	Service->TickNode(*Tree, nullptr, 0.f);
	TestTrue(TEXT("Valid target recovers output after failures"), Blackboard->IsVectorValueSet(TEXT("Location")));
	Target->Destroy();
	Service->TickNode(*Tree, nullptr, 0.f);
	TestFalse(TEXT("Destroyed target invalidates stale output"), Blackboard->IsVectorValueSet(TEXT("Location")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAITaskFailureTest, "Limen.AI.BehaviorTree.TaskFailures",
	LIMEN_AI_TEST_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenAITaskFailureTest::RunTest(const FString& Parameters)
{
	LimenAITests::FWorld Local;
	LimenAITests::FWorld Foreign;
	if (!TestNotNull(TEXT("Local world"), Local.World) || !TestNotNull(TEXT("Foreign world"), Foreign.World)) { return false; }
	if (!TestNotNull(TEXT("Local world AI system"), UAISystem::GetCurrentSafe(Local.World))
		|| !TestNotNull(TEXT("Foreign world AI system"), UAISystem::GetCurrentSafe(Foreign.World))) { return false; }
	TestNull(TEXT("Task fixture deliberately has no navigation system"), Local.World->GetNavigationSystem());
	auto* Controller = Local.World->SpawnActor<AAIController>();
	auto* Pawn = Local.World->SpawnActor<APawn>();
	auto* ForeignTarget = Foreign.World->SpawnActor<AActor>();
	if (!TestNotNull(TEXT("Controller"), Controller) || !TestNotNull(TEXT("Pawn"), Pawn) || !TestNotNull(TEXT("Foreign target"), ForeignTarget)) { return false; }
	auto* Tree = NewObject<UBehaviorTreeComponent>(Controller);
	Tree->RegisterComponent();
	Controller->BrainComponent = Tree;
	auto* Blackboard = LimenAITests::MakeBlackboard(Tree);
	if (!TestNotNull(TEXT("Initialized blackboard"), Blackboard) || !TestEqual(TEXT("Tree has AI owner"), Tree->GetAIOwner(), Controller)) { return false; }
	TestTrue(TEXT("Controller caches the initialized fixture blackboard"), Controller->GetBlackboardComponent() == Blackboard);
	TestTrue(TEXT("Tree shares the controller blackboard"), Tree->GetBlackboardComponent() == Blackboard);
	auto* Find = NewObject<UFindClosestDoor>();
	auto* Move = NewObject<UMoveAwayFromActor>();
	auto* Open = NewObject<UOpenDoor>();
	auto* Chase = NewObject<UChasePlayer>();
	FLimenAITestAccess::Configure(Move);
	FLimenAITestAccess::Configure(Open);
	TestEqual(TEXT("Find rejects unpossessed controller"), Find->ExecuteTask(*Tree, nullptr), EBTNodeResult::Failed);
	TestEqual(TEXT("Move rejects unpossessed controller"), Move->ExecuteTask(*Tree, nullptr), EBTNodeResult::Failed);
	TestEqual(TEXT("Chase rejects unpossessed controller"), Chase->ExecuteTask(*Tree, nullptr), EBTNodeResult::Failed);
	Controller->Possess(Pawn);
	if (!TestTrue(TEXT("Controller possesses fixture pawn"), Controller->GetPawn() == Pawn)) { return false; }
	TestEqual(TEXT("Find fails without interaction component"), Find->ExecuteTask(*Tree, nullptr), EBTNodeResult::Failed);
	TestEqual(TEXT("Open fails with unset door"), Open->ExecuteTask(*Tree, nullptr), EBTNodeResult::Failed);
	Blackboard->SetValueAsObject(TEXT("Target"), Pawn);
	TestEqual(TEXT("Open rejects non-door actors"), Open->ExecuteTask(*Tree, nullptr), EBTNodeResult::Failed);
	TestEqual(TEXT("Move fails cleanly without navigation"), Move->ExecuteTask(*Tree, nullptr), EBTNodeResult::Failed);
	Blackboard->SetValueAsObject(TEXT("Target"), ForeignTarget);
	TestEqual(TEXT("Move rejects cross-world target"), Move->ExecuteTask(*Tree, nullptr), EBTNodeResult::Failed);
	Blackboard->ClearValue(TEXT("Target"));
	TestEqual(TEXT("Move rejects target cleared between executions"), Move->ExecuteTask(*Tree, nullptr), EBTNodeResult::Failed);
	TestEqual(TEXT("Chase fails when world has no player"), Chase->ExecuteTask(*Tree, nullptr), EBTNodeResult::Failed);
	Controller->UnPossess();
	TestEqual(TEXT("Find handles pawn loss after execution"), Find->ExecuteTask(*Tree, nullptr), EBTNodeResult::Failed);
	TestEqual(TEXT("Move handles pawn loss after execution"), Move->ExecuteTask(*Tree, nullptr), EBTNodeResult::Failed);
	return true;
}

#endif