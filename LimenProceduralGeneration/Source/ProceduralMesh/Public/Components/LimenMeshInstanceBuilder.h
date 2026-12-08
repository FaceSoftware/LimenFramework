// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Subsystems/LimenGlobalRandomStreamSubsystem.h"
#include "LimenMeshInstanceBuilder.generated.h"

class FThreadedFunction;

/**
 * @brief Parameters describing the volume in which mesh instances are generated.
 */
USTRUCT()
struct FGenerationParameters
{
	GENERATED_BODY()

	/** @brief Minimum corner of the generation area. */
	UPROPERTY(EditAnywhere)
	FVector Origin = FVector::ZeroVector;
	/** @brief Maximum corner of the generation area (used with Origin to build the bounding box). */
	UPROPERTY(EditAnywhere)
	FVector Length = FVector::ZeroVector;
	/** @brief Fixed offset applied between instances along each axis. */
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", EditCondition="!bRandomOffset"))
	FVector MeshOffset = FVector::ZeroVector;
	/** @brief When true, a random per-instance offset is drawn instead of the fixed MeshOffset. */
	UPROPERTY(EditAnywhere)
	bool bRandomOffset = false;
	/** @brief Upper bound of the random per-instance offset. */
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", EditCondition="bRandomOffset"))
	FVector RandomOffsetMax = FVector::ZeroVector;
	/** @brief Lower bound of the random per-instance offset. */
	UPROPERTY(EditAnywhere, meta=(ClampMin="0", EditCondition="bRandomOffset"))
	FVector RandomOffsetMin = FVector::ZeroVector;

	/**
	 * @brief Returns the offset to apply along the given axis.
	 * @param Axis The axis to query.
	 * @return The fixed MeshOffset component, or a random value between RandomOffsetMin and
	 * RandomOffsetMax when bRandomOffset is true.
	 */
	float GetOffset(EAxis::Type Axis) const
	{
		if (bRandomOffset)
		{
			ULimenGlobalRandomStreamSubsystem* GlobalRandomStream = ULimenGlobalRandomStreamSubsystem::Get();
			switch (Axis)
			{
			case EAxis::X:
				return GlobalRandomStream->RandomFloatRange(RandomOffsetMax.X, RandomOffsetMin.X);

			case EAxis::Y:
				return GlobalRandomStream->RandomFloatRange(RandomOffsetMax.Y, RandomOffsetMin.Y);

			case EAxis::Z:
				return GlobalRandomStream->RandomFloatRange(RandomOffsetMax.Z, RandomOffsetMin.Z);

			default:
				return 0.f;
			}
		}

		switch (Axis)
		{
		case EAxis::X:
			return MeshOffset.X;

		case EAxis::Y:
			return MeshOffset.Y;

		case EAxis::Z:
			return MeshOffset.Z;

		default:
			return 0.f;
		}
	}

	/** @brief Returns the maximum offset per axis (fixed MeshOffset or RandomOffsetMax). */
	FVector GetMaxOffset() const
	{
		return bRandomOffset ? RandomOffsetMax : MeshOffset;
	}
};

/**
 * @brief Base component that fills a bounding volume with instances of its static mesh.
 * Generates a boundary shell grid of instances sized to the mesh's bounding box;
 * subclasses override point generation and spawning (e.g. ULimenRandomMeshInstance).
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class PROCEDURALMESH_API ULimenMeshInstanceBuilder : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	/** @brief Sets default values for this component's properties. */
	ULimenMeshInstanceBuilder();
	/** @brief Does not spawn instances automatically; spawning is triggered via StartSpawningInstances(). */
	virtual void BeginPlay() override;

	/** @brief Rebuilds the instance area bounding box and regenerates all instances. */
	UFUNCTION(BlueprintCallable, Category="Limen|Random Mesh Instance", CallInEditor)
	virtual void StartSpawningInstances();

protected:
	/** @brief Parameters describing the generation volume. */
	UPROPERTY(EditAnywhere,  Category="Generation Parameters")
	FGenerationParameters GenerationParams;
	
	/** @brief Bounding volume currently used for instance placement. */
	FBox InstanceAreaBoundingBox;
	
private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FLimenMeshGridTest;
	friend class FLimenMeshRegenerationTest;
	friend class FLimenMeshInvalidGeometryTest;
	friend class FLimenMeshScalingPerformanceTest;
	friend class FLimenMeshRepeatedLifecycleStressTest;
#endif

	/** @brief Indices of the instances added by the last SpawnInstances call. */
	TArray<int32> InstanceIndices;

	/**
	 * @brief Computes the positions at which instances are placed, forming a boundary shell grid.
	 * @return Array of points in component space; empty when the mesh or generation box is invalid.
	 */
	virtual TArray<FVector> CalculatePoints() const;
	/** @brief Clears existing instances and adds one instance per calculated point. */
	virtual void SpawnInstances();
};
