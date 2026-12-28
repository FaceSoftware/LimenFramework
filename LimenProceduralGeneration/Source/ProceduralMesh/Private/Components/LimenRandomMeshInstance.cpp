// Copyright Face Software. All Rights Reserved.


// Implementation of ULimenRandomMeshInstance: picks one random mesh from StaticMeshes and
// scatters randomized instances (position, rotation and scale) inside the generation box,
// using the global random stream for all randomness.

#include "Components/LimenRandomMeshInstance.h"

#include "Subsystems/LimenGlobalRandomStreamSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogLimenRandomMeshInstance, Log, All);


/** @brief Initializes defaults for random mesh instance generation. */
ULimenRandomMeshInstance::ULimenRandomMeshInstance()
{
	PrimaryComponentTick.bCanEverTick = false;

	NumberOfInstances = 1;
	MaxScale = 1.f;
	MinScale = 1.f;
}

/** @brief Selects a candidate mesh and regenerates its randomized instances. */
void ULimenRandomMeshInstance::StartSpawningInstances()
{
	if (StaticMeshes.IsEmpty())
	{
		return;
	}
	
	auto* GlobalRandomStream = ULimenGlobalRandomStreamSubsystem::Get();
	check(GlobalRandomStream)
	
	const uint32 RandomIndex = GlobalRandomStream->GetGlobalRandomStream()->RandRange(0, StaticMeshes.Num() - 1);
	UStaticMesh* Mesh = StaticMeshes[RandomIndex].LoadSynchronous();
	if (!Mesh)
	{
		UE_LOG(LogLimenRandomMeshInstance, Warning, TEXT("%s: StaticMeshes[%u] is unset or failed to load; keeping the current mesh and instances."),
			*GetPathName(), RandomIndex);
		return;
	}
	SetStaticMesh(Mesh);

	InstanceAreaBoundingBox = FBox(GenerationParams.Origin, GenerationParams.Length);
	
	ClearInstances();
	SpawnInstances();
}

/** @brief Generates random positions within the configured instance bounds. */
TArray<FVector> ULimenRandomMeshInstance::CalculatePoints() const
{
	TArray<FVector> OutPoints;
	OutPoints.SetNum(NumberOfInstances);

	auto* GlobalRandomStream = ULimenGlobalRandomStreamSubsystem::Get();
	check(GlobalRandomStream)

	for (int i = 0; i < NumberOfInstances; ++i)
	{
		const FVector Point = GlobalRandomStream->GetGlobalRandomStream()->RandPointInBox(InstanceAreaBoundingBox);
		OutPoints[i] = Point;
	}

	return OutPoints;
}

/** @brief Builds and adds instance transforms with randomized rotation and scale. */
void ULimenRandomMeshInstance::SpawnInstances()
{
	const FTransform RootTransform = GetComponentTransform();
	const TArray<FVector> Points = CalculatePoints();

	TArray<FTransform> Transforms;
	Transforms.Reserve(Points.Num());

	auto* GlobalRandomStream = ULimenGlobalRandomStreamSubsystem::Get();
	check(GlobalRandomStream)

	for (const auto& Point : Points)
	{
		FRotator Rotation = FRotator(
			GlobalRandomStream->GetGlobalRandomStream()->FRandRange(MinRotation.Pitch, MaxRotation.Pitch),
			GlobalRandomStream->GetGlobalRandomStream()->FRandRange(MinRotation.Yaw, MaxRotation.Yaw),
			GlobalRandomStream->GetGlobalRandomStream()->FRandRange(MinRotation.Roll, MaxRotation.Roll)
			);		

		const float ScaleMultiplier = GlobalRandomStream->GetGlobalRandomStream()->FRandRange(MinScale, MaxScale);
		const FVector Scale = FVector(ScaleMultiplier);

		const FTransform InstanceTransform = FTransform(Rotation, Point, Scale) * RootTransform;
		Transforms.Push(InstanceTransform);
	}

	AddInstances(Transforms, false, true);
}
