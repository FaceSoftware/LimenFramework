// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "LimenGridSpawner.generated.h"


/**
 * @brief Scene component that spawns a rectangular grid of child actor nodes for grid-based gameplay.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENCORE_API ULimenGridSpawner : public USceneComponent
{
	GENERATED_BODY()

public:
	/** @brief Sets default grid dimensions and node offset values. */
	ULimenGridSpawner();
	/** @brief Rebuilds the grid if one already exists when the component is created. */
	virtual void OnComponentCreated() override;
	/** @brief Cleans up spawned grid nodes when the component is destroyed. */
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;
	/** @brief Creates the grid on startup if configuration allows it. */
	virtual void BeginPlay() override;

	/** @brief Spawns the grid of node actors defined by the current configuration. */
	UFUNCTION(BlueprintCallable, CallInEditor)
	void CreateGrid();

	/**
	 * @brief Checks whether the current configuration permits creating a grid.
	 * @return True if a grid can be created, false otherwise.
	 */
	virtual bool CanCreateGrid() const;

protected:
	/** @brief Number of grid columns along X. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid", meta=(ClampMin="3"))
	int32 GridX;
	/** @brief Number of grid rows along Y. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid", meta=(ClampMin="3"))
	int32 GridY;
	/** @brief Actor class spawned for each grid node. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid")
	TSubclassOf<AActor> GridNodeActorClass;
	/** @brief Per-node offset applied to the grid layout. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid")
	FVector2D GridNodeOffset;

	/** @brief Returns all spawned grid node components. */
	TArray<UChildActorComponent*> GetNodes() const;
	/**
	 * @brief Returns the grid node component at a flat index.
	 * @param Index Flat index into the grid (row-major over X and Y).
	 */
	UChildActorComponent* GetNodeAt(const int32 Index) const;
	/**
	 * @brief Returns the grid node component at 2D grid coordinates.
	 * @param Coordinates Grid cell coordinates.
	 */
	UChildActorComponent* GetNodeByCoordinate(const FIntVector2& Coordinates) const;
	/**
	 * @brief Returns the actor of the grid node at 2D grid coordinates.
	 * @param Coordinates Grid cell coordinates.
	 * @return The node's actor, or nullptr if the node or its actor is invalid.
	 */
	AActor* GetNodeActorByCoordinate(const FIntVector2& Coordinates) const;

	/**
	 * @brief Blueprint event fired after the grid has been created.
	 * @param InGridNode The spawned grid node components.
	 */
	virtual void GridCreated(const TArray<UChildActorComponent*>& InGridNode);

private:
	/** @brief Weak references to the spawned grid node components. */
	TArray<TWeakObjectPtr<UChildActorComponent>> GridNodes;

	/** @brief Destroys all spawned grid nodes and clears the stored references. */
	void CleanupGrid();
};
