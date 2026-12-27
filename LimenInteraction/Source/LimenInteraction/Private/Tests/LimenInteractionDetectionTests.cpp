// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "LimenInteractionDetectionTestTypes.h"
#include "Tests/LimenInventoryNetworkTestTypes.h"
#include "Components/BoxComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
/** Owns a game world and provides helpers for spawning detector test actors. */
struct FDetectionWorld
{
	/** Game world used for detection scenarios. */
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	/** Creates and initializes the test world. */
	FDetectionWorld()
	{
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		World->InitializeActorsForPlay(FURL());
	}
	/** Destroys the world and its engine context. */
	~FDetectionWorld()
	{
		World->DestroyWorld(false);
		GEngine->DestroyWorldContext(World);
	}
	/** Spawns and begins play for an actor at the requested location. */
	template <typename T> T* Spawn(const FVector& Location = FVector::ZeroVector)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		T* Actor = World->SpawnActor<T>(Location, FRotator::ZeroRotator, Params);
		if (Actor) { Actor->DispatchBeginPlay(); }
		return Actor;
	}
	/** Creates and registers an interaction detector owned by the actor. */
	template <typename T> T* Detector(AActor* Owner)
	{
		T* Component = NewObject<T>(Owner);
		Component->SetInteractionRange(500.f);
		Component->RegisterComponent();
		return Component;
	}
	/** Creates a configured interactable area attached to the actor. */
	ULimenDetectionTestArea* Area(AActor* Owner, const FVector& Offset = FVector::ZeroVector)
	{
		auto* Component = NewObject<ULimenDetectionTestArea>(Owner);
		Component->SetupAttachment(Owner->GetRootComponent());
		Component->SetRelativeLocation(Offset);
		Component->SetBoxExtent(FVector(15.f));
		Component->RegisterComponent();
		Component->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Component->SetCollisionResponseToAllChannels(ECR_Overlap);
		return Component;
	}
};

/** Ticks an interaction component once using the test world's frame duration. */
void Detect(ULimenInteractionComponent* Component)
{
	Component->TickComponent(0.016f, LEVELTICK_All, nullptr);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenLineDetectionTest, "Limen.Interaction.Detection.LineFilteringAndDestruction",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies line detection filters inactive, obstructed, destroyed, and distant targets. */
bool FLimenLineDetectionTest::RunTest(const FString& Parameters)
{
	FDetectionWorld Context;
	auto* Pawn = Context.Spawn<ALimenDetectionTestPawn>();
	auto* Line = Context.Detector<ULimenDetectionTestLine>(Pawn);
	auto* NearActor = Context.Spawn<ALimenDetectionTestTarget>(FVector(100, 0, 0));
	auto* Near = Context.Area(NearActor);
	auto* FarActor = Context.Spawn<ALimenDetectionTestTarget>(FVector(200, 0, 0));
	auto* Far = Context.Area(FarActor);
	auto* ObstacleActor = Context.Spawn<ALimenDetectionTestTarget>(FVector(50, 0, 0));
	auto* Obstacle = NewObject<UBoxComponent>(ObstacleActor);
	Obstacle->SetupAttachment(ObstacleActor->GetRootComponent());
	Obstacle->SetBoxExtent(FVector(10));
	Obstacle->RegisterComponent();
	Obstacle->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Obstacle->SetCollisionResponseToAllChannels(ECR_Overlap);
	Detect(Line);
	TestTrue(TEXT("Skips noninteractable overlaps and selects nearest area"), Line->GetCurrentInteractableComponent() == Near);
	Near->Deactivate();
	Detect(Line);
	TestTrue(TEXT("Inactive area cannot intercept detection"), Line->GetCurrentInteractableComponent() == Far);
	Obstacle->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Detect(Line);
	TestTrue(TEXT("Solid obstruction prevents interaction behind it"), Line->GetCurrentInteractableComponent() == nullptr);
	Obstacle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FarActor->Destroy();
	Detect(Line);
	TestTrue(TEXT("Destroyed target clears selection"), Line->GetCurrentInteractableComponent() == nullptr);
	Near->Activate(false);
	Line->SetInteractionRange(50.f);
	Detect(Line);
	TestTrue(TEXT("Out-of-range target excluded"), Line->GetCurrentInteractableComponent() == nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProximityDetectionTest, "Limen.Interaction.Detection.ProximityMembership",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies proximity membership across multiple components and actor lifecycle changes. */
bool FLimenProximityDetectionTest::RunTest(const FString& Parameters)
{
	FDetectionWorld Context;
	auto* Pawn = Context.Spawn<ALimenDetectionTestPawn>();
	Context.Area(Pawn);
	auto* Target = Context.Spawn<ALimenDetectionTestTarget>(FVector(1000, 0, 0));
	auto* First = Context.Area(Target, FVector(-900, 0, 0));
	auto* Second = Context.Area(Target, FVector(-800, 0, 0));
	auto* Inactive = Context.Area(Target, FVector(-700, 0, 0));
	Inactive->Deactivate();
	auto* Proximity = Context.Detector<ULimenProximityInteractionComponent>(Pawn);
	Proximity->RestartInteraction();
	TestEqual(TEXT("Scans all component positions, not actor origin or self"), Proximity->GetAllInteractablesInRange().Num(), 2);
	TestTrue(TEXT("First offset area found"), Proximity->GetAllInteractablesInRange().Contains(First));
	TestTrue(TEXT("Second offset area found"), Proximity->GetAllInteractablesInRange().Contains(Second));
	Detect(Proximity);
	TestTrue(TEXT("Closest component selected"), Proximity->GetCurrentInteractableComponent() == First);
	First->SetWorldLocation(FVector(800, 0, 0));
	First->UpdateOverlaps();
	TestTrue(TEXT("Actor remains while another area overlaps"), Proximity->GetAllInteractableActorsInRange().Contains(Target));
	Detect(Proximity);
	TestTrue(TEXT("Departed component no longer selected"), Proximity->GetCurrentInteractableComponent() == Second);
	Proximity->RestartInteraction();
	TestEqual(TEXT("Restart rebuilds without stale entries"), Proximity->GetAllInteractablesInRange().Num(), 1);
	Target->Destroy();
	Detect(Proximity);
	TestTrue(TEXT("Destroyed components absent from public set"), Proximity->GetAllInteractablesInRange().IsEmpty());
	TestTrue(TEXT("Destroyed actors absent from public set"), Proximity->GetAllInteractableActorsInRange().IsEmpty());
	TestTrue(TEXT("Destroyed proximity target cleared"), Proximity->GetCurrentInteractableComponent() == nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInteractionSessionTest, "Limen.Interaction.Detection.SessionAndEventOrder",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies interaction start, stop, hover ordering, and teardown behavior. */
bool FLimenInteractionSessionTest::RunTest(const FString& Parameters)
{
	FDetectionWorld Context;
	auto* Pawn = Context.Spawn<ALimenDetectionTestPawn>();
	auto* Line = Context.Detector<ULimenDetectionTestLine>(Pawn);
	auto* Target = Context.Spawn<ALimenDetectionTestTarget>(FVector(100, 0, 0));
	auto* Area = Context.Area(Target);
	TArray<FString> Events;
	Area->OnInteract.AddLambda([&](AController*, APawn*) { Events.Add(TEXT("target-start")); });
	Area->OnInteractionStopped.AddLambda([&](AController*, APawn*) { Events.Add(TEXT("target-stop")); });
	Line->OnInteract.AddLambda([&](AActor*, ULimenInteractableComponent*) { Events.Add(TEXT("source-start")); });
	Line->Interact();
	Line->Interact();
	TestEqual(TEXT("Repeated start emits exactly one target and one source event"), FString::Join(Events, TEXT(",")), FString(TEXT("target-start,source-start")));
	TestTrue(TEXT("Target state active"), Area->IsBeingInteracted());
	Line->StopInteraction();
	Line->StopInteraction();
	TestEqual(TEXT("Stop reaches active target even before first hover tick"), FString::Join(Events, TEXT(",")), FString(TEXT("target-start,source-start,target-stop")));
	TestFalse(TEXT("Target state stopped"), Area->IsBeingInteracted());
	TestTrue(TEXT("Actor recognized by component rather than interface"), ULimenInteractionComponent::IsInteractableActor(Target));
	TestTrue(TEXT("Explicit actor interaction succeeds"), Line->Interact(static_cast<const AActor*>(Target)));
	Line->StopInteraction();
	TestFalse(TEXT("Null actor rejected on an owned source"), Line->Interact(static_cast<const AActor*>(nullptr)));
	TestFalse(TEXT("Null component rejected on an owned source"), Line->Interact(static_cast<ULimenInteractableComponent*>(nullptr)));
	Events.Reset();
	Area->OnHoverStart.AddLambda([&](AController*, APawn*) { Events.Add(TEXT("hover-a")); });
	Area->OnHoverEnd.AddLambda([&](AController*, APawn*) { Events.Add(TEXT("unhover-a")); });
	Detect(Line);
	auto* Other = Context.Spawn<ALimenDetectionTestTarget>(FVector(75, 0, 0));
	auto* OtherArea = Context.Area(Other);
	OtherArea->OnHoverStart.AddLambda([&](AController*, APawn*) { Events.Add(TEXT("hover-b")); });
	Detect(Line);
	TestEqual(TEXT("Old hover ends before replacement begins"), FString::Join(Events, TEXT(",")), FString(TEXT("hover-a,unhover-a,hover-b")));
	Line->Interact();
	Line->EndPlay(EEndPlayReason::RemovedFromWorld);
	TestFalse(TEXT("Source teardown stops active target"), OtherArea->IsBeingInteracted());
	Area->OnInteract.Clear();
	Area->OnInteractionStopped.Clear();
	Area->OnHoverStart.Clear();
	Area->OnHoverEnd.Clear();
	OtherArea->OnHoverStart.Clear();
	Line->OnInteract.Clear();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenPhysicsDetectionTest, "Limen.Interaction.Detection.PhysicsTraceFiltering",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies physics detection honors collision filtering and destroyed targets. */
bool FLimenPhysicsDetectionTest::RunTest(const FString& Parameters)
{
	FDetectionWorld Context;
	auto* Pawn = Context.Spawn<ALimenDetectionTestPawn>();
	auto* Physics = Context.Detector<ULimenDetectionTestPhysics>(Pawn);
	auto* Target = Context.Spawn<ALimenDetectionTestTarget>(FVector(100, 0, 0));
	auto* Area = Context.Area(Target);
	Area->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Detect(Physics);
	TestTrue(TEXT("Blocking interactable detected by real physics scene"), Physics->GetCurrentInteractableComponent() == Area);
	Area->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Detect(Physics);
	TestTrue(TEXT("Ignored channel excluded"), Physics->GetCurrentInteractableComponent() == nullptr);
	Area->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	int32 SourceEvents = 0;
	Physics->OnInteract.AddLambda([&](AActor*, ULimenInteractableComponent*) { ++SourceEvents; });
	Physics->Interact();
	Physics->StopInteraction();
	TestEqual(TEXT("Nonphysics interaction still notifies source"), SourceEvents, 1);
	Physics->OnInteract.Clear();
	TestFalse(TEXT("Nonsimulating target can stop safely without pawn/controller parameters"), Area->IsBeingInteracted());
	Target->Destroy();
	Detect(Physics);
	TestTrue(TEXT("Physics selection clears destroyed target"), Physics->GetCurrentInteractableComponent() == nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenPhysicsGrabLifecycleTest, "Limen.Interaction.Detection.PhysicsGrabLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies physics grabbing, release, reactivation, and component teardown. */
bool FLimenPhysicsGrabLifecycleTest::RunTest(const FString& Parameters)
{
	FDetectionWorld Context;
	auto* Pawn = Context.Spawn<ALimenDetectionTestPawn>();
	auto* Controller = Context.Spawn<APlayerController>();
	if (!TestTrue(TEXT("Concrete local controller created"), Controller != nullptr)) { return false; }
	Controller->SetAsLocalPlayerController();
	auto* Physics = Context.Detector<ULimenDetectionTestPhysics>(Pawn);
	Physics->SetupInteractionParams(Controller, Pawn);
	auto* Target = Context.Spawn<ALimenDetectionTestTarget>(FVector(100, 0, 0));
	auto* Area = Context.Area(Target);
	Area->EnablePhysicsInteraction(true);
	Area->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Area->SetCollisionResponseToAllChannels(ECR_Block);
	Area->SetEnableGravity(false);
	Area->SetSimulatePhysics(true);
	if (!TestTrue(TEXT("Native box has a real simulated body"), Area->IsSimulatingPhysics())) { return false; }
	Physics->Interact();
	auto* Handle = Pawn->FindComponentByClass<UPhysicsHandleComponent>();
	if (!TestTrue(TEXT("Physics handle created during component BeginPlay"), Handle != nullptr)) { return false; }
	TestTrue(TEXT("Handle grabs native box without external assets"), Handle->GetGrabbedComponent() == Area);
	Detect(Physics);
	TestTrue(TEXT("Held component remains selected despite trace exclusion"), Physics->GetCurrentInteractableComponent() == Area);
	TestTrue(TEXT("Detection does not spuriously stop held interaction"), Area->IsBeingInteracted());
	Physics->StopInteraction();
	TestTrue(TEXT("Explicit stop releases handle"), Handle->GetGrabbedComponent() == nullptr);
	TestFalse(TEXT("Explicit stop clears target state"), Area->IsBeingInteracted());
	Physics->Interact();
	TestTrue(TEXT("Released box can be grabbed again"), Handle->GetGrabbedComponent() == Area);
	Area->Deactivate();
	TestFalse(TEXT("Deactivated box stops simulation before disabling collision"), Area->IsSimulatingPhysics());
	TestTrue(TEXT("Deactivated box disables collision"), Area->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
	Area->Deactivate();
	Detect(Physics);
	TestTrue(TEXT("Disabling held area releases handle"), Handle->GetGrabbedComponent() == nullptr);
	TestFalse(TEXT("Disabling held area stops target"), Area->IsBeingInteracted());
	Area->Activate(false);
	TestTrue(TEXT("Reactivated box restores physics-compatible collision"), Area->GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics);
	TestTrue(TEXT("Reactivated box restores channel responses"), Area->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block);
	TestTrue(TEXT("Reactivated box resumes simulation after restoring collision"), Area->IsSimulatingPhysics());
	Physics->Interact();
	TestTrue(TEXT("Reactivated box can be grabbed again"), Handle->GetGrabbedComponent() == Area);
	Physics->EndPlay(EEndPlayReason::RemovedFromWorld);
	TestFalse(TEXT("Teardown stops held target"), Area->IsBeingInteracted());
	TestTrue(TEXT("Teardown unregisters native handle"), !Handle->IsRegistered());
	TestTrue(TEXT("Teardown releases held box"), Handle->GetGrabbedComponent() == nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDetectionNegativeTest, "Limen.Interaction.Detection.DetachedAndCollisionRestore",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies detached detector behavior and interactable collision restoration. */
bool FLimenDetectionNegativeTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<ULimenDetectionTestLine> Line(NewObject<ULimenDetectionTestLine>());
	TStrongObjectPtr<ULimenDetectionTestPhysics> Physics(NewObject<ULimenDetectionTestPhysics>());
	TStrongObjectPtr<ULimenDetectionTestProximity> Proximity(NewObject<ULimenDetectionTestProximity>());
	auto CheckDetached = [this](auto* Component)
	{
		Component->RestartInteraction();
		Component->SetupInteractionParams(nullptr, nullptr);
		Component->Interact();
		TestFalse(TEXT("Detached actor interaction rejected"), Component->Interact(static_cast<const AActor*>(nullptr)));
		TestFalse(TEXT("Detached component interaction rejected"), Component->Interact(static_cast<ULimenInteractableComponent*>(nullptr)));
		Component->StopInteraction();
		Component->DetectDetached();
		TestTrue(TEXT("Detached selection empty"), Component->GetCurrentInteractableComponent() == nullptr);
	};
	CheckDetached(Line.Get());
	CheckDetached(Physics.Get());
	CheckDetached(Proximity.Get());
	Physics->StopWithoutHandle();
	FDetectionWorld Context;
	auto* Target = Context.Spawn<ALimenDetectionTestTarget>();
	auto* NoView = Context.Detector<ULimenDetectionTestLine>(Target);
	Detect(NoView);
	TestTrue(TEXT("Generic actor without pawn/controller viewpoint has no detection"), NoView->GetCurrentInteractableComponent() == nullptr);
	NoView->Interact();
	TestTrue(TEXT("Missing viewpoint cannot start an interaction"), NoView->GetCurrentInteractableComponent() == nullptr);
	NoView->SetInteractionRange(-1.f);
	TestEqual(TEXT("Negative runtime range clamped"), NoView->GetInteractionRange(), 0.f);
	auto* Area = Context.Area(Target);
	Area->Deactivate();
	Area->Deactivate();
	Area->Activate(false);
	TestTrue(TEXT("Repeated deactivation preserves original collision mode"), Area->GetCollisionEnabled() == ECollisionEnabled::QueryOnly);
	TestTrue(TEXT("Repeated deactivation preserves original collision responses"), Area->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Overlap);
	TestFalse(TEXT("Reactivation does not enable simulation on a query-only area"), Area->IsSimulatingPhysics());
	Area->EnablePhysicsInteraction(true);
	TestTrue(TEXT("Authored physics interaction flag honored"), Area->AllowPhysicsInteraction());
	Area->EnablePhysicsInteraction(false);
	TestFalse(TEXT("Physics interaction can be disabled"), Area->AllowPhysicsInteraction());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDerivedComponentQueryTest, "Limen.Interaction.Detection.DerivedComponentQuery",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies typed component queries return only components of the requested type. */
bool FLimenDerivedComponentQueryTest::RunTest(const FString& Parameters)
{
	FDetectionWorld Context;
	auto* Item = Context.Spawn<ALimenNetworkTestItem>();
	auto* Area = Context.Area(Item);
	auto* Plain = NewObject<ULimenInteractableComponent>(Item);
	Plain->RegisterComponent();
	const TArray<ULimenDetectionTestArea*> Derived = Item->GetInteractableComponents<ULimenDetectionTestArea>();
	TestTrue(TEXT("Only the derived component is returned, without null entries"), Derived.Num() == 1 && Derived[0] == Area);
	TestEqual(TEXT("Base query returns every component"),
		Item->GetInteractableComponents<ULimenInteractableComponent>().Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProxyCloneInteractionTest, "Limen.Interaction.Detection.ProxyCloneSpawnsOnce",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies interacting with the clone of a proxy does not spawn another clone. */
bool FLimenProxyCloneInteractionTest::RunTest(const FString& Parameters)
{
	FDetectionWorld Context;
	auto* Pawn = Context.Spawn<ALimenDetectionTestPawn>();
	auto* Source = Context.Detector<ULimenDetectionTestFixed>(Pawn);
	auto* Proxy = Context.Spawn<ALimenDetectionTestProxyTarget>();
	auto* ProxyArea = CastChecked<ULimenDetectionTestArea>(Proxy->GetRootComponent());
	ProxyArea->SetUsedAsProxy(true);
	Source->Target = ProxyArea;
	Source->Interact();
	Source->StopInteraction();

	TArray<ALimenDetectionTestProxyTarget*> Clones;
	for (TActorIterator<ALimenDetectionTestProxyTarget> It(Context.World); It; ++It)
	{
		if (*It != Proxy) { Clones.Add(*It); }
	}
	if (!TestEqual(TEXT("Proxy interaction spawns one clone"), Clones.Num(), 1)) { return false; }

	auto* CloneArea = CastChecked<ULimenDetectionTestArea>(Clones[0]->GetRootComponent());
	TestFalse(TEXT("Clone is not a proxy"), CloneArea->UsedAsProxyInteractable());
	Source->Target = CloneArea;
	Source->Interact();
	TestTrue(TEXT("Clone receives the interaction"), CloneArea->IsBeingInteracted());
	Source->StopInteraction();

	int32 TargetCount = 0;
	for (TActorIterator<ALimenDetectionTestProxyTarget> It(Context.World); It; ++It) { ++TargetCount; }
	TestEqual(TEXT("Interacting with the clone spawns nothing more"), TargetCount, 2);
	TestFalse(TEXT("Clone stays visible"), Clones[0]->IsHidden());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDetectionScalingTest, "LimenPerformance.Interaction.Detection.NearbyActors",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter)

/** Measures line and proximity detection across increasing nearby actor counts. */
bool FLimenDetectionScalingTest::RunTest(const FString& Parameters)
{
	for (const int32 Count : {1, 32, 128})
	{
		FDetectionWorld Context;
		auto* Pawn = Context.Spawn<ALimenDetectionTestPawn>();
		auto* Line = Context.Detector<ULimenDetectionTestLine>(Pawn);
		auto* Proximity = Context.Detector<ULimenProximityInteractionComponent>(Pawn);
		ULimenDetectionTestArea* Nearest = nullptr;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			auto* Target = Context.Spawn<ALimenDetectionTestTarget>(FVector(100 + Index * 2, 0, 0));
			auto* Area = Context.Area(Target);
			if (Index == 0) { Nearest = Area; }
		}
		Proximity->RestartInteraction();
		TestEqual(TEXT("All nearby components discovered"), Proximity->GetAllInteractablesInRange().Num(), Count);
		for (auto* Detector : TArray<ULimenInteractionComponent*>{Line, Proximity})
		{
			Detect(Detector);
			const double Start = FPlatformTime::Seconds();
			for (int32 Iteration = 0; Iteration < 256; ++Iteration) { Detect(Detector); }
			const double Elapsed = FPlatformTime::Seconds() - Start;
			TestTrue(TEXT("Measurement retains nearest target"), Detector->GetCurrentInteractableComponent() == Nearest);
			AddInfo(FString::Printf(TEXT("Detection actors=%d detector=%s iterations=256 total_ms=%.3f us_per_tick=%.3f"),
				Count, *Detector->GetClass()->GetName(), Elapsed * 1000, Elapsed * 1000000 / 256));
		}
	}
	return true;
}

#endif