// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Components/Interaction/LimenLineTraceInteractionComponent.h"
#include "Components/Interaction/LimenPhysicsInteractionComponent.h"
#include "Components/Interaction/LimenProximityInteractionComponent.h"
#include "Components/Interactable/LimenInteractableComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Pawn.h"
#include "LimenInteractionDetectionTestTypes.generated.h"

/** Line-trace detector exposing protected update behavior to tests. */
UCLASS()
class ULimenDetectionTestLine : public ULimenLineTraceInteractionComponent
{
	GENERATED_BODY()
public:
	/** Initializes deterministic trace settings for the test world. */
	ULimenDetectionTestLine() { InteractionCollisionChannel = ECC_Visibility; LineTraceRadius = 2.f; }
	/** Runs a detection update without requiring an active world tick. */
	void DetectDetached() { UpdateInteraction(0.016f); }
};

/** Physics detector exposing its update and no-handle stop paths to tests. */
UCLASS()
class ULimenDetectionTestPhysics : public ULimenPhysicsInteractionComponent
{
	GENERATED_BODY()
public:
	/** Exercises stopping when no physics handle exists. */
	void StopWithoutHandle() { InteractionStopped(nullptr); }
	/** Runs a detection update without requiring an active world tick. */
	void DetectDetached() { UpdateInteraction(0.016f); }
};

/** Proximity detector exposing update behavior to tests. */
UCLASS()
class ULimenDetectionTestProximity : public ULimenProximityInteractionComponent
{
	GENERATED_BODY()
public:
	/** Runs a detection update without requiring an active world tick. */
	void DetectDetached() { UpdateInteraction(0.016f); }
};

/** Interactable area exposing physics-interaction configuration to tests. */
UCLASS()
class ULimenDetectionTestArea : public ULimenInteractableComponent
{
	GENERATED_BODY()
public:
	/** Sets whether this area permits physics interaction. */
	void EnablePhysicsInteraction(bool bEnabled) { bAllowPhysicsInteraction = bEnabled; }
	/** Sets whether this area acts as a proxy for a spawned clone. */
	void SetUsedAsProxy(bool bEnabled) { bUsedAsProxyInteractable = bEnabled; }
};

/** Detector that always targets the component chosen by the test. */
UCLASS()
class ULimenDetectionTestFixed : public ULimenInteractionComponent
{
	GENERATED_BODY()
public:
	/** Component reported by the next detection update. */
	TWeakObjectPtr<ULimenInteractableComponent> Target;
	/** Selects the configured component without running a trace. */
	virtual void UpdateInteraction(const float DeltaTime) override { SetCurrentInteractable(Target.Get()); }
};

/** Actor whose interactable area is a default subobject, so spawned clones copy its settings. */
UCLASS()
class ALimenDetectionTestProxyTarget : public AActor
{
	GENERATED_BODY()
public:
	/** Creates the interactable area as the actor's root. */
	ALimenDetectionTestProxyTarget() { RootComponent = CreateDefaultSubobject<ULimenDetectionTestArea>(TEXT("Area")); }
};

/** Minimal pawn with a collision-free root for interaction tests. */
UCLASS()
class ALimenDetectionTestPawn : public APawn
{
	GENERATED_BODY()
public:
	/** Creates a collision-free root and removes the default eye offset. */
	ALimenDetectionTestPawn()
	{
		RootComponent = CreateDefaultSubobject<USphereComponent>(TEXT("Root"));
		CastChecked<USphereComponent>(RootComponent)->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		BaseEyeHeight = 0.f;
	}
};

/** Minimal actor target with a scene root for interaction tests. */
UCLASS()
class ALimenDetectionTestTarget : public AActor
{
	GENERATED_BODY()
public:
	/** Creates the target's scene root component. */
	ALimenDetectionTestTarget() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
};