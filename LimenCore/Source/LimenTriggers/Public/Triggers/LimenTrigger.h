// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenGameplayActor.h"
#include "LimenTrigger.generated.h"

class UBoxComponent;

UCLASS(Abstract, NotBlueprintable)
/** Base actor that dispatches collision overlap and hit events. */
class LIMENTRIGGERS_API ALimenTrigger : public ALimenGameplayActor
{
	GENERATED_BODY()

public:
	/** Creates the trigger collision component. */
	ALimenTrigger();
	/** Binds collision delegates when play begins. */
	virtual void BeginPlay() override;
	/** Unbinds collision delegates before the actor is removed. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Returns the box component used to detect trigger interactions. */
	UFUNCTION(BlueprintCallable, Category="Limen|Triggers")
	UBoxComponent* GetCollisionComponent() const { return CollisionComponent.Get(); }

protected:
	/** Handles actors entering the trigger's collision area. */
	UFUNCTION()
	virtual void ComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                                   UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	                                   const FHitResult& SweepResult);

	/** Handles actors leaving the trigger's collision area. */
	UFUNCTION()
	virtual void ComponentEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                                 UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	/** Handles a hit reported by the trigger's collision component. */
	UFUNCTION()
	virtual void ComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	                          FVector NormalImpulse, const FHitResult& Hit);

private:
	/** Box component that defines the trigger's collision area. */
	UPROPERTY(EditDefaultsOnly, BlueprintGetter="GetCollisionComponent", Category="Limen|Components")
	TObjectPtr<UBoxComponent> CollisionComponent;
};
