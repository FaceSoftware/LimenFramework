// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LimenDynamicSpawnerComponent.generated.h"


/**
 * @brief Abstract component that repeatedly spawns actors on a timer until a cap is reached.
 * Subclasses decide when to spawn and where, via ShouldSpawn and GetSpawnTransform.
 */
UCLASS(Abstract)
class LIMENMANAGEDSPAWNS_API ULimenDynamicSpawnerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** @brief Constructor with default interval, retries and spawn cap. */
	ULimenDynamicSpawnerComponent();
	
	/** @brief Starts the repeating spawn timer; asserts if it is already running. */
	void StartTimer();
	/** @brief Stops the spawn timer; asserts if it is not running. */
	void StopTimer();
	/** @brief Returns whether the spawn timer is currently active. */
	bool IsTimerActive() const;
	/** @brief Returns whether a class to spawn has been configured. */
	bool IsActorSet() const;
	/** @brief Destroys every actor spawned by this component. */
	void DespawnAllActors();


	/** @brief Returns weak references to all actors spawned so far. */
	TArray<TWeakObjectPtr<AActor>> GetSpawnedActors();

protected:
	/** @brief Class spawned on each timer tick. */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	TSubclassOf<AActor> ClassToSpawn;
	/** @brief Seconds between spawn attempts. */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	float SpawnInterval;
	/** @brief Maximum number of actors spawned before the timer stops itself. */
	UPROPERTY(EditDefaultsOnly, Category="Limen", meta=(ClampMin="1"))
	int32 MaxSpawns;
	/**
	 * @brief Extra attempts to find a valid spawn location within one timer tick after the first one fails.
	 * 0 means a single attempt with no retries; -1 means one attempt per tick, retrying on later ticks until it succeeds.
	 */
	UPROPERTY(EditDefaultsOnly, Category="Limen", meta=(ClampMin="-1"))
	int32 MaxSpawnRetries;

	/** @brief Weak references to actors spawned by this component. */
	UPROPERTY()
	TArray<TWeakObjectPtr<AActor>> SpawnedActors;
	
	/** @brief Hook deciding whether a spawn should happen now; always true in the base class. */
	virtual bool ShouldSpawn();
	/** @brief Hook producing the spawn transform; identity at the component origin in the base class. */
	virtual bool GetSpawnTransform(FTransform& OutTransform);
	/** @brief Hook producing spawn parameters; always-spawn collision handling in the base class. */
	virtual FActorSpawnParameters GetSpawnParameters();

private:
	/** @brief Handle of the repeating spawn timer. */
	FTimerHandle SpawnTimerHandle;

	/** @brief Timer callback that retries transform generation then spawns one actor, stopping at MaxSpawns. */
	void Wrapper_TrySpawn();
};

/**
 * @brief Dynamic spawner that picks random reachable navigation points around a center.
 * Spawned actors face back toward the spawn center.
 * @deprecated Use an Environment Query (EQS) to pick spawn locations in a ULimenDynamicSpawnerComponent subclass.
 */
UCLASS()
class UE_DEPRECATED(5.5, "ULimenRangedDynamicSpawner is deprecated. Use an Environment Query (EQS) in a ULimenDynamicSpawnerComponent subclass instead.") LIMENMANAGEDSPAWNS_API ULimenRangedDynamicSpawner : public ULimenDynamicSpawnerComponent
{
	GENERATED_BODY()

public:
	/** @brief Constructor; zeroes both spawn ranges. */
	ULimenRangedDynamicSpawner();
	
protected:
	/** @brief Minimum spawn radius (reserved for subclasses; the base uses MaxSpawnRange only). */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	float MinSpawnRange;
	/** @brief Maximum radius around the center in which random spawn points are chosen. */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	float MaxSpawnRange;

	/** @brief Picks a random reachable nav point within MaxSpawnRange facing the spawn center; false when none is found. */
	virtual bool GetSpawnTransform(FTransform& OutTransform) override;
	/** @brief Returns the point spawns are centered around; the world origin in the base class. */
	virtual FVector GetSpawnCenter();
};
