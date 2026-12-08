// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CollisionQueryParams.h"
#include "Namespaces/LimenCoreMath.h"
#include "Components/ActorComponent.h"
#include "LimenConeTraceComponent.generated.h"


/** @brief Delegate broadcast when an actor's inside-cone state changes; carries the actor and its new state. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FActorConeUpdate, AActor*, Actor, const bool, bIsInside);

/**
 * @brief Component that tracks which actors are inside a cone volume defined by FConeData,
 * broadcasting OnConeCollisionUpdate whenever an actor enters or leaves the cone.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENCORE_API ULimenConeTraceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** @brief Broadcast when an actor's inside-cone state changes. */
	UPROPERTY(BlueprintAssignable)
	FActorConeUpdate OnConeCollisionUpdate;
	
	/** @brief Constructor forwarding to the base object initializer. */
	explicit ULimenConeTraceComponent(const FObjectInitializer& ObjectInitializer);
	/** @brief Initializes the line trace query parameters on startup. */
	virtual void BeginPlay() override;
	/** @brief Re-evaluates cone membership for all tracked actors each tick. */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * @brief Adds an actor to the set ignored by the cone's line traces.
	 * @param Actor Actor to ignore.
	 */
	void AddLineTraceActorToIgnore(AActor* Actor);
	
	/**
	 * @brief Starts tracking the given actor's membership in the cone.
	 * @param InActor Actor to check against the cone each tick.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Cone Trace")
	void AddActorToCheck(AActor* InActor);
	
	/** @brief Resets tracked state when the component is activated. */
	virtual void Activate(bool bReset) override;
	/** @brief Clears tracked state when the component is deactivated. */
	virtual void Deactivate() override;

	/**
	 * @brief Sets the cone geometry used for membership tests.
	 * @param InConeData Cone definition (apex, orientation, height, angle).
	 */
	void SetConeData(const FConeData& InConeData);

protected:
	/** @brief Collision channel used by the cone's line traces. */
	UPROPERTY(EditDefaultsOnly)
	TEnumAsByte<ECollisionChannel> LineTraceCollisionChannel;
	
private:
	/*
	bool CreateConeMesh();
	void DestroyConeMesh();
	*/

	/** @brief Cone geometry defining the tracked volume. */
	FConeData ConeData;

	// virtual bool IsActorInsideMesh(const AActor* Test);

	/** @brief Actors being checked against the cone, mapped to their last known inside state. */
	UPROPERTY()
	TMap<AActor*, bool> ActorsToCheck;

	/** @brief Query parameters applied to the cone's line traces. */
	FCollisionQueryParams LineTraceQueryParams;

	/** @brief Actors excluded from the cone's line traces. */
	UPROPERTY()
	TArray<AActor*> IgnoredActors;

	/**
	 * @brief Tests whether an actor is inside the cone volume.
	 * @param Test Actor to test.
	 * @return True if the actor is inside the cone, false otherwise.
	 */
	bool IsActorInCone(const AActor* Test);
};
