// Copyright Face Software. All Rights Reserved.

/** @brief Automation tests for Limen component boundaries: command dispatch, grid spawner bounds and snap anchor lifecycle. */
#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenComponentBoundaryTestTypes.h"
#include "Components/ChildActorComponent.h"
#include "Components/LimenSnapAnchorComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
/** @brief RAII fixture creating an isolated game world with helpers to spawn actors and attach components. */
struct FCoreComponentWorld
{
	/** @brief Isolated game world owned by this fixture. */
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	/** @brief Creates the world and makes it current for the engine. */
	FCoreComponentWorld() { GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World); }
	/** @brief Destroys the world and its context. */
	~FCoreComponentWorld() { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); }
	/** @brief Spawns a bare actor with a registered root scene component. */
	AActor* Actor()
	{
		AActor* Result = World->SpawnActor<AActor>();
		USceneComponent* Root = NewObject<USceneComponent>(Result);
		Result->AddInstanceComponent(Root);
		Result->SetRootComponent(Root);
		Root->RegisterComponent();
		return Result;
	}
	/**
	 * @brief Creates a component of type T on the owner, attached to its root and registered.
	 * @tparam T Component type to create.
	 * @param Owner Actor owning the component.
	 * @return The created, registered component.
	 */
	template<typename T> T* Component(AActor* Owner)
	{
		T* Result = NewObject<T>(Owner);
		Owner->AddInstanceComponent(Result);
		Result->SetupAttachment(Owner->GetRootComponent());
		Result->RegisterComponent();
		return Result;
	}
};
}

/** @brief Verifies command dispatch, payload preservation and activation gating of ULimenCommandComponent. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenCommandActivationTest, "Limen.Core.Components.CommandActivationAndPayload",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenCommandActivationTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<ULimenCommandComponent> Component(NewObject<ULimenCommandComponent>());
	TStrongObjectPtr<ULimenComponentCommandProbe> Probe(NewObject<ULimenComponentCommandProbe>());
	Component->OnCommandRequested.AddDynamic(Probe.Get(), &ULimenComponentCommandProbe::Requested);
	Component->SetActiveFlag(true);
	Component->ExecuteCommand(TEXT("Use"), FName(TEXT("Key")), Probe.Get());
	TestEqual(TEXT("Single-argument overload dispatches once"), Probe->Calls, 1);
	TestEqual(TEXT("Command identity preserved"), Probe->LastCommand, FName(TEXT("Use")));
	TestTrue(TEXT("Arguments and requestor preserved"), Probe->LastArguments == TArray<FName>{TEXT("Key")} && Probe->LastRequestor.Get() == Probe.Get());
	Component->SetActiveFlag(false);
	Component->ExecuteCommand(TEXT("Ignored"), TArray<FName>{}, nullptr);
	TestEqual(TEXT("Disabled command component is silent"), Probe->Calls, 1);
	Component->SetActiveFlag(true);
	Component->ExecuteCommand(TEXT("Empty"), TArray<FName>{}, nullptr);
	TestEqual(TEXT("Reactivated component dispatches"), Probe->Calls, 2);
	TestTrue(TEXT("Empty arguments and missing requestor are preserved"), Probe->LastArguments.IsEmpty() && !Probe->LastRequestor.IsValid());
	return true;
}

/** @brief Verifies grid spawner bounds checking, regeneration cleanup and invalid configuration rejection. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGridSpawnerBoundaryTest, "Limen.Core.Components.GridSpawnerBoundsAndCleanup",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenGridSpawnerBoundaryTest::RunTest(const FString& Parameters)
{
	FCoreComponentWorld Fixture;
	AActor* Owner = Fixture.Actor();
	auto* Grid = Fixture.Component<ULimenComponentTestGrid>(Owner);
	Grid->Configure(3, 3, ALimenComponentGridNode::StaticClass());
	Grid->CreateGrid();
	if (!TestEqual(TEXT("Three-by-three grid creates nine nodes"), Grid->Nodes().Num(), 9)) { return false; }
	TestNotNull(TEXT("Last coordinate is valid"), Grid->Node(2, 2));
	TestNull(TEXT("Negative X cannot alias previous row"), Grid->Node(-1, 1));
	TestNull(TEXT("Overflowing X cannot alias next row"), Grid->Node(3, 0));
	TestNull(TEXT("Negative Y rejected"), Grid->Node(0, -1));
	TestNull(TEXT("Overflowing Y rejected"), Grid->Node(0, 3));
	TestNull(TEXT("Extreme coordinates cannot overflow indexing"), Grid->Node(MAX_int32, MAX_int32));
	TArray<TWeakObjectPtr<UChildActorComponent>> OldNodes;
	for (auto* Node : Grid->Nodes()) { OldNodes.Add(Node); }
	Grid->CreateGrid();
	TestEqual(TEXT("Regeneration replaces, not appends"), Grid->Nodes().Num(), 9);
	for (const auto& Old : OldNodes) { TestFalse(TEXT("Regeneration destroys old nodes"), Old.IsValid()); }
	TArray<TWeakObjectPtr<UChildActorComponent>> Nodes;
	for (auto* Node : Grid->Nodes()) { Nodes.Add(Node); }
	Grid->DestroyComponent();
	for (const auto& Node : Nodes) { TestFalse(TEXT("Destroying spawner cleans owned child components"), Node.IsValid()); }
	auto* Invalid = Fixture.Component<ULimenComponentTestGrid>(Owner);
	Invalid->Configure(MAX_int32, MAX_int32, AActor::StaticClass());
	TestFalse(TEXT("Overflowing grid dimensions rejected before allocation"), Invalid->CanCreateGrid());
	Invalid->Configure(3, 3, nullptr);
	TestFalse(TEXT("Missing node class rejected"), Invalid->CanCreateGrid());
	return true;
}

/** @brief Verifies snap anchor attach/detach behavior and cleanup when either side is destroyed. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSnapAnchorLifecycleTest, "Limen.Core.Components.SnapAnchorLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenSnapAnchorLifecycleTest::RunTest(const FString& Parameters)
{
	FCoreComponentWorld Fixture;
	AActor* Source = Fixture.Actor();
	AActor* Target = Fixture.Actor();
	Target->SetActorLocationAndRotation(FVector(300, -100, 50), FRotator(0, 35, 0));
	auto* Snap = Fixture.Component<ULimenSnapAnchorComponent>(Source);
	Snap->SetRelativeLocation(FVector(25, 10, 0));
	auto* Point = Fixture.Component<ULimenAnchorPointComponent>(Target);
	Point->SetRelativeLocation(FVector(10, -5, 0));
	Snap->AnchorTo(Point);
	TestTrue(TEXT("Snap component aligns with target point"), Snap->GetComponentTransform().Equals(Point->GetComponentTransform(), 0.01));
	TestTrue(TEXT("Relationship visible on both sides"), Snap->GetCurrentAnchor() == Point && Point->HasAnyAnchoredComponents());
	Snap->RemoveCurrentAnchor();
	TestNull(TEXT("Removal clears current anchor"), Snap->GetCurrentAnchor());
	TestFalse(TEXT("Removal clears target relationship"), Point->HasAnyAnchoredComponents());
	TestNull(TEXT("Removal detaches actor"), Source->GetAttachParentActor());
	Snap->RemoveCurrentAnchor();
	Snap->AnchorTo(Point, false);
	Snap->DestroyComponent();
	TestFalse(TEXT("Destroying snap unregisters it at the point"), Point->HasAnyAnchoredComponents());
	auto* Replacement = Fixture.Component<ULimenSnapAnchorComponent>(Source);
	Replacement->AnchorTo(Point);
	Point->DestroyComponent();
	TestNull(TEXT("Destroying point clears surviving snap"), Replacement->GetCurrentAnchor());
	return true;
}

#endif