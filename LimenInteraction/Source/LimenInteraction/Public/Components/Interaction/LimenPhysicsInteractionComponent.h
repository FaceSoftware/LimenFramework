// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "CollisionQueryParams.h"
#include "LimenInteractionComponent.h"
#include "Engine/HitResult.h"
#include "LimenPhysicsInteractionComponent.generated.h"


class ULimenInteractableComponent;
struct FCollisionQueryParams;
class UPhysicsHandleComponent;

/** Interaction component that grabs and moves physics bodies with a physics handle. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENINTERACTION_API ULimenPhysicsInteractionComponent : public ULimenInteractionComponent
{
	GENERATED_BODY()

public:
	/** Creates the component and its physics-handle support. */
	ULimenPhysicsInteractionComponent();
	/** Releases any held body and cleans up physics interaction state. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	/** Collision channel used to locate physics objects to grab. */
	UPROPERTY(EditAnywhere, Category="Interaction")
	TEnumAsByte<ECollisionChannel> TraceChannel;
	/** Linear stiffness applied by the physics handle. */
	UPROPERTY(EditAnywhere, Category="Interaction")
	float HandleLinearStiffness;
	/** Linear damping applied by the physics handle. */
	UPROPERTY(EditAnywhere, Category="Interaction")
	float HandleLinearDamping;
	/** Angular stiffness applied by the physics handle. */
	UPROPERTY(EditAnywhere, Category="Interaction")
	float HandleAngularStiffness;
	/** Angular damping applied by the physics handle. */
	UPROPERTY(EditAnywhere, Category="Interaction")
	float HandleAngularDamping;
	/** Impulse strength applied when throwing a held object. */
	UPROPERTY(EditAnywhere, Category="Interaction")
	float ThrowImpulseStrength;
	/** Speed used to interpolate the held object's target transform. */
	UPROPERTY(EditAnywhere, Category="Interaction")
	float InterpolationSpeed;

	/** Creates and configures the physics handle and trace state. */
	virtual void SetupInteraction() override;
	/** Updates the held object's target position from the owner's view. */
	virtual void UpdateInteraction(const float DeltaTime) override;
	/** Grabs the interactable physics body when interaction begins. */
	virtual void Interacted(ULimenInteractableComponent* Component) override;
	/** Releases the physics body when interaction ends. */
	virtual void InteractionStopped(ULimenInteractableComponent* Component) override;

private:
	/** Physics handle used to manipulate the currently grabbed body. */
	TWeakObjectPtr<UPhysicsHandleComponent> PhysicsHandle;
	/** Result of the latest physics-object trace. */
	FHitResult OutHit;
	/** Options used by the physics-object trace. */
	FCollisionQueryParams TraceQueryParams;
	/** Collision responses used by the physics-object trace. */
	FCollisionResponseParams TraceResponseParams;
	/** World-space position at which the grabbed body was attached. */
	FVector GrabLocation;
	/** Relative rotation recorded when the body was grabbed. */
	FRotator GrabRotation;
};
