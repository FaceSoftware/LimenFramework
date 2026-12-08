// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenMeshInstanceBuilder.h"
#include "LimenRandomMeshInstance.generated.h"

class ULimenGlobalRandomStreamSubsystem;

/**
 * @brief Randomly spawns instances of a static mesh around an area.
 * Picks one random mesh from StaticMeshes and scatters NumberOfInstances copies
 * within the generation bounding box, using the global random stream for placement,
 * rotation and scale.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class PROCEDURALMESH_API ULimenRandomMeshInstance : public ULimenMeshInstanceBuilder
{
	GENERATED_BODY()

public:
	/** @brief Sets default values for this component's properties. */
	ULimenRandomMeshInstance();

	/** @brief Picks a random mesh from StaticMeshes and spawns the randomized instances. */
	virtual void StartSpawningInstances() override;
	
protected:	
	/** @brief Number of instances to spawn. */
	UPROPERTY(EditAnywhere,  Category="Limen|Params", meta=(ClampMin="0"))
	uint16 NumberOfInstances;
	/** @brief Maximum random rotation applied to each instance. */
	UPROPERTY(EditAnywhere,  Category="Limen|Params")
	FRotator MaxRotation;
	/** @brief Minimum random rotation applied to each instance. */
	UPROPERTY(EditAnywhere,  Category="Limen|Params")
	FRotator MinRotation;
	/** @brief Maximum uniform scale applied to each instance. */
	UPROPERTY(EditAnywhere,  Category="Limen|Params", meta=(ClampMin="0"))
	float MaxScale;
	/** @brief Minimum uniform scale applied to each instance. */
	UPROPERTY(EditAnywhere,  Category="Limen|Params", meta=(ClampMin="0"))
	float MinScale;
	/** @brief Candidate meshes; one is chosen at random when spawning starts. */
	UPROPERTY(EditAnywhere,  Category="Limen|Params")
	TArray<TSoftObjectPtr<UStaticMesh>> StaticMeshes;

private:
	/** @brief Generates random points inside the instance area bounding box. @return One point per requested instance. */
	virtual TArray<FVector> CalculatePoints() const override;
	/** @brief Spawns instances with random rotation and scale at the calculated points. */
	virtual void SpawnInstances() override;
};
