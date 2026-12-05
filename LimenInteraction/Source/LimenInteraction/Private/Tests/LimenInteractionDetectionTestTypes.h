// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Components/Interaction/LimenLineTraceInteractionComponent.h"
#include "Components/Interaction/LimenPhysicsInteractionComponent.h"
#include "Components/Interaction/LimenProximityInteractionComponent.h"
#include "Components/Interactable/LimenInteractableComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Pawn.h"
#include "LimenInteractionDetectionTestTypes.generated.h"

UCLASS()
class ULimenDetectionTestLine : public ULimenLineTraceInteractionComponent
{
	GENERATED_BODY()
public:
	ULimenDetectionTestLine() { InteractionCollisionChannel = ECC_Visibility; LineTraceRadius = 2.f; }
	void DetectDetached() { UpdateInteraction(0.016f); }
};

UCLASS()
class ULimenDetectionTestPhysics : public ULimenPhysicsInteractionComponent
{
	GENERATED_BODY()
public:
	void StopWithoutHandle() { InteractionStopped(nullptr); }
	void DetectDetached() { UpdateInteraction(0.016f); }
};

UCLASS()
class ULimenDetectionTestProximity : public ULimenProximityInteractionComponent
{
	GENERATED_BODY()
public:
	void DetectDetached() { UpdateInteraction(0.016f); }
};

UCLASS()
class ULimenDetectionTestArea : public ULimenInteractableComponent
{
	GENERATED_BODY()
public:
	void EnablePhysicsInteraction(bool bEnabled) { bAllowPhysicsInteraction = bEnabled; }
};

UCLASS()
class ALimenDetectionTestPawn : public APawn
{
	GENERATED_BODY()
public:
	ALimenDetectionTestPawn()
	{
		RootComponent = CreateDefaultSubobject<USphereComponent>(TEXT("Root"));
		CastChecked<USphereComponent>(RootComponent)->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		BaseEyeHeight = 0.f;
	}
};

UCLASS()
class ALimenDetectionTestTarget : public AActor
{
	GENERATED_BODY()
public:
	ALimenDetectionTestTarget() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }
};