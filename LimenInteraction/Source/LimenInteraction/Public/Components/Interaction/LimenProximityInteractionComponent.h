// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenInteractionComponent.h"
#include "LimenProximityInteractionComponent.generated.h"


class USphereComponent;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENINTERACTION_API ULimenProximityInteractionComponent : public ULimenInteractionComponent
{
	GENERATED_BODY()

public:
	TSet<ULimenInteractableComponent*> GetAllInteractablesInRange() const;
	TSet<AActor*> GetAllInteractableActorsInRange() const;
	
	virtual void BeginDestroy() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void RestartInteraction() override;

protected:
	UPROPERTY(EditDefaultsOnly, Category="Interaction Component")
	bool bScanInteractionFromViewEnd;
	
	virtual void SetupInteraction() override;
	virtual void UpdateInteraction(const float DeltaTime) override;

	UFUNCTION()
	virtual void OnInteractionSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	UFUNCTION()
	virtual void OnInteractionSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
	
	bool IsInsideSphere(const UPrimitiveComponent* InteractableComponent) const;

	void CheckActorsInInsideRadius();
	
private:
	TStrongObjectPtr<USphereComponent> InteractionSphere;
	TSet<TWeakObjectPtr<ULimenInteractableComponent>> ComponentsInSphere;
	TSet<TWeakObjectPtr<AActor>> ActorsInSphere;
	
};
