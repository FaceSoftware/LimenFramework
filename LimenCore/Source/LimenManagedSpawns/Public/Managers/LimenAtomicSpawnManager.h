// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenGameplayManager.h"
#include "LimenAtomicSpawnManager.generated.h"


class ALimenAtomicSpawnManager;
class ULimenAtomicSpawner;

/**
 * @brief Configuration describing one item type to spawn through tag-matched spawners.
 */
USTRUCT()
struct LIMENMANAGEDSPAWNS_API FAtomicSpawnParameters
{
	GENERATED_BODY()

	/** @brief Actor class to spawn. */
	UPROPERTY(EditAnywhere, Category="Limen")
	TSubclassOf<AActor> ActorClass;

	/** @brief Tag matched against spawner component tags to select which spawners may spawn this item. */
	UPROPERTY(EditAnywhere, Category="Limen")
	FName SpawnTag;

	/** @brief Total number of items to spawn across all matching spawners. */
	UPROPERTY(EditAnywhere, Category="Limen", meta=(ClampMin="0", EditCondition=bUseTotalAmount))
	int32 TotalAmount;
	
	/** @brief Whether to cap how many items a single spawner may produce. */
	UPROPERTY(EditAnywhere, Category="Limen", meta=(InlineEditConditionToggle))
	bool bUseMaxAmountPerSpawner;
	/** @brief Maximum number of items one spawner may produce when the cap is enabled. */
	UPROPERTY(EditAnywhere, Category="Limen", meta=(ClampMin="0", EditCondition=bUseMaxAmountPerSpawner))
	int32 MaxAmountPerSpawner;

	/** @brief Minimum number of items one spawner must produce when the floor is enabled. */
	UPROPERTY(EditAnywhere, Category="Limen", meta=(ClampMin="0", EditCondition=bUseMinAmountPerSpawner))
	int32 MinAmountPerSpawner;

	/** @brief Whether spawned items are dropped onto the floor below their spawn point. */
	UPROPERTY(EditAnywhere, Category="Limen", meta=(ClampMin="0", EditCondition=bUseMinAmountPerSpawner))
	bool bSnapToFloor;

	/** @brief Constructor with default amounts and snap disabled. */
	FAtomicSpawnParameters();

private:
	friend ALimenAtomicSpawnManager;

	/** @brief Number of items already spawned for this parameter set; managed by the spawn manager. */
	int32 SpawnedAmount;
};

/**
 * @brief Gameplay manager that spawns configured item sets through tag-matched atomic spawners.
 * Distributes each item type across matching spawners while respecting per-spawner min/max caps.
 */
UCLASS()
class LIMENMANAGEDSPAWNS_API ALimenAtomicSpawnManager : public ALimenGameplayManager
{
	GENERATED_BODY()

public:
	/** @brief Constructor. */
	ALimenAtomicSpawnManager();

	/**
	 * @brief Spawns the given item parameter sets through matching spawners.
	 * @param ItemParameters Per-item spawn configuration.
	 * @return All actors spawned during this call.
	 */
	TArray<AActor*> SpawnItems(const TArray<FAtomicSpawnParameters>& ItemParameters);
	/** @brief Spawns the configured SpawnParameters array and returns all spawned actors. */
	TArray<AActor*> SpawnItems();

protected:
	/** @brief Item parameter sets spawned by SpawnItems() when called without arguments. */
	UPROPERTY(EditDefaultsOnly, Category="Spawn Parameters")
	TArray<FAtomicSpawnParameters> SpawnParameters;

private:
	/** @brief Returns all spawners in the world whose tags match the given spawn tag. */
	TArray<ULimenAtomicSpawner*> GetItemSpawners(const FName& SpawnerTag) const;
	/** @brief Computes how many items a single spawner should produce given the parameter caps and remaining amount. */
	static int32 GetAmountToSpawnForSingleSpawner(const FAtomicSpawnParameters& Params);
	/** @brief Sums the total amount across all parameter sets. */
	static int32 GetTargetItemCount(const TArray<FAtomicSpawnParameters>& Params);
	/** @brief Checks whether the given spawners can collectively satisfy a parameter set's requirements. */
	static bool CanSpawnAllItems(const FAtomicSpawnParameters& Param, const TArray<ULimenAtomicSpawner*>& Spawners);
};
