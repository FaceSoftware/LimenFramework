// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenInteractionComponent.h"
#include "LimenProximityInteractionComponent.generated.h"


class USphereComponent;

/** Finds interactable actors overlapping a sphere around the interaction owner. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENINTERACTION_API ULimenProximityInteractionComponent : public ULimenInteractionComponent
{
	GENERATED_BODY()

public:
	/** Returns interactable components currently inside the proximity sphere. */
	TSet<ULimenInteractableComponent*> GetAllInteractablesInRange() const;
	/** Returns actors currently represented by interactables inside the sphere. */
	TSet<AActor*> GetAllInteractableActorsInRange() const;
	
	/** Releases proximity tracking before this component is destroyed. */
	virtual void BeginDestroy() override;
	/** Removes overlap bindings and tracked targets when play ends. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	/** Reinitializes the selected target from the current set of nearby actors. */
	virtual void RestartInteraction() override;

protected:
	/** When enabled, chooses the closest visible target from the view endpoint. */
	UPROPERTY(EditDefaultsOnly, Category="Interaction Component")
	bool bScanInteractionFromViewEnd;
	
	/** Creates the overlap sphere and binds its overlap events. */
	virtual void SetupInteraction() override;
	/** Refreshes the current target from tracked proximity candidates. */
	virtual void UpdateInteraction(const float DeltaTime) override;

	/** Tracks a newly overlapping actor and its interactable components. */
	UFUNCTION()
	virtual void OnInteractionSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	/** Removes an actor and its interactable components after it exits the sphere. */
	UFUNCTION()
	virtual void OnInteractionSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
	
	/** Tests whether the component's bounds intersect the interaction sphere. */
	bool IsInsideSphere(const UPrimitiveComponent* InteractableComponent) const;

	/** Rechecks tracked actors against the sphere's current radius. */
	void CheckActorsInInsideRadius();
	
private:
	/** Proximity volume attached to the interaction owner. */
	TStrongObjectPtr<USphereComponent> InteractionSphere;
	/** Interactable components currently overlapping the sphere. */
	TSet<TWeakObjectPtr<ULimenInteractableComponent>> ComponentsInSphere;
	/** Actors currently overlapping the sphere. */
	TSet<TWeakObjectPtr<AActor>> ActorsInSphere;
	
};
