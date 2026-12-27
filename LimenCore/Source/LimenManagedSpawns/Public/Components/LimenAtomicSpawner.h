// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenGameplayActor.h"
#include "Managers/LimenAtomicSpawnManager.h"
#include "Runtime/Engine/Classes/Components/BoxComponent.h"
#include "LimenAtomicSpawner.generated.h"


/**
 * @brief Volume component that spawns actors at random points inside its box bounds.
 * Spawned actors are tracked so managers can query how many items a spawner produced,
 * and optionally snapped to the floor below them.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENMANAGEDSPAWNS_API ULimenAtomicSpawner : public UBoxComponent
{
	GENERATED_BODY()

public:
	/** @brief Constructor; disables collision and configures always-spawn parameters. */
	ULimenAtomicSpawner();

	/**
	 * @brief Spawns the given number of actors at random points inside this spawner's bounds.
	 * @param Class Actor class to spawn.
	 * @param Amount Number of actors to spawn; ignored when not positive.
	 * @param bSnapToFloor Whether to drop each spawned actor onto the floor below it.
	 * @return The successfully spawned actors; empty when inactive or invalid inputs are given.
	 */
	TArray<AActor*> SpawnItem(const TSubclassOf<AActor>& Class, const int32 Amount, const bool bSnapToFloor);
	/**
	 * @brief Checks whether this spawner matches a spawn tag.
	 * @param Test Tag to test against; None matches spawners without any tags.
	 * @return True when the tag is compatible with this spawner's component tags.
	 */
	bool IsTagCompatible(const FName& Test) const;
	/** @brief Returns how many actors this spawner has spawned so far. */
	int32 GetSpawnedItemsCount() const;
	
protected:

private:
	/** @brief Actors spawned by this spawner, kept for count queries. */
	UPROPERTY()
	TArray<AActor*> SpawnedActors;

	/** @brief Spawn parameters applied to every actor spawned from this volume. */
	FActorSpawnParameters SpawnParams;

	/** @brief Drops the item onto the floor below it using a downward line trace. */
	void SnapToFloor(AActor* Item) const;
};

/**
 * @brief Gameplay actor wrapping an atomic spawner volume as its root component.
 */
UCLASS()
class LIMENMANAGEDSPAWNS_API ALimenAtomicSpawnerActor : public ALimenGameplayActor
{
	GENERATED_BODY()

public:
	/** @brief Constructor; creates the spawner component and makes it the root. */
	explicit ALimenAtomicSpawnerActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	/** @brief The atomic spawner volume defining where items are spawned. */
	UPROPERTY(EditAnywhere)
	TObjectPtr<ULimenAtomicSpawner> AtomicSpawnerComponent;
	
};
