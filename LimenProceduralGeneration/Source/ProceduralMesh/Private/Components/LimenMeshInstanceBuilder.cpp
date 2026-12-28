// Copyright Face Software. All Rights Reserved.


#include "Components/LimenMeshInstanceBuilder.h"

#include "Engine/StaticMesh.h"


/** @brief Disables ticking because instances are generated only on request. */
ULimenMeshInstanceBuilder::ULimenMeshInstanceBuilder()
{
	PrimaryComponentTick.bCanEverTick = false;
}

/** @brief Leaves instance generation explicit rather than starting it automatically. */
void ULimenMeshInstanceBuilder::BeginPlay()
{
	// StartSpawningInstances();
	Super::BeginPlay();
}

/** @brief Updates the placement bounds and regenerates instances when a mesh is assigned. */
void ULimenMeshInstanceBuilder::StartSpawningInstances()
{
	if (!GetStaticMesh())
	{
		return;
	}
	
	InstanceAreaBoundingBox = FBox(GenerationParams.Origin, GenerationParams.Length);
	SpawnInstances();
}

/** @brief Computes boundary-shell grid positions from mesh bounds and generation settings. */
TArray<FVector> ULimenMeshInstanceBuilder::CalculatePoints() const
{
	if (!GetStaticMesh() || !InstanceAreaBoundingBox.IsValid ||
		InstanceAreaBoundingBox.Min.ContainsNaN() || InstanceAreaBoundingBox.Max.ContainsNaN())
	{
		return {};
	}

	const FBox MeshBoundingBox = GetStaticMesh()->GetBoundingBox();
	if (!MeshBoundingBox.IsValid) { return {}; }

	FVector SpawnAreaLengthVector;
	SpawnAreaLengthVector.X = InstanceAreaBoundingBox.Max[0] - InstanceAreaBoundingBox.Min[0];
	SpawnAreaLengthVector.Y = InstanceAreaBoundingBox.Max[1] - InstanceAreaBoundingBox.Min[1];
	SpawnAreaLengthVector.Z = InstanceAreaBoundingBox.Max[2] - InstanceAreaBoundingBox.Min[2];
	
	FVector MeshLengthVector;
	MeshLengthVector.X = MeshBoundingBox.Max[0] - MeshBoundingBox.Min[0] + GenerationParams.GetMaxOffset().X;
	MeshLengthVector.Y = MeshBoundingBox.Max[1] - MeshBoundingBox.Min[1] + GenerationParams.GetMaxOffset().Y;
	MeshLengthVector.Z = MeshBoundingBox.Max[2] - MeshBoundingBox.Min[2] + GenerationParams.GetMaxOffset().Z;

	if (SpawnAreaLengthVector.ContainsNaN() || SpawnAreaLengthVector.GetMin() <= 0 ||
		MeshLengthVector.ContainsNaN() || MeshLengthVector.GetMin() <= 0)
	{
		return {};
	}

	UE::Math::TIntVector3<int32> NumberOfInstances;
	NumberOfInstances.X = FMath::FloorToInt32(FMath::RoundToPositiveInfinity(SpawnAreaLengthVector.X / MeshLengthVector.X)); 
	NumberOfInstances.Y = FMath::FloorToInt32(FMath::RoundToPositiveInfinity(SpawnAreaLengthVector.Y / MeshLengthVector.Y));
	NumberOfInstances.Z = FMath::FloorToInt32(FMath::RoundToPositiveInfinity(SpawnAreaLengthVector.Z / MeshLengthVector.Z));

	TArray<FVector> OutPoints;
	for (int x = 0; x < NumberOfInstances.X; x++)
	{
		const float OffsetX = GenerationParams.GetOffset(EAxis::X);
		for (int y = 0; y < NumberOfInstances.Y; ++y)
		{
			const float OffsetY = GenerationParams.GetOffset(EAxis::Y);
			for (int z = 0; z < NumberOfInstances.Z; ++z)
			{
				const float OffsetZ = GenerationParams.GetOffset(EAxis::Z);

				// Only boundary cells are emitted, producing a hollow shell of instances around the volume.
				if (x == 0 || x == NumberOfInstances.X - 1 ||
					y == 0 || y == NumberOfInstances.Y - 1 ||
					z == 0 || z == NumberOfInstances.Z - 1 )
				{
					FVector TempPoint;
					TempPoint.X = InstanceAreaBoundingBox.Min.X + x * MeshLengthVector.X + OffsetX;
					TempPoint.Y = InstanceAreaBoundingBox.Min.Y + y * MeshLengthVector.Y + OffsetY;
					TempPoint.Z = InstanceAreaBoundingBox.Min.Z + z * MeshLengthVector.Z + OffsetZ;
					OutPoints.Push(TempPoint);
				}
			}
		}
	}

	return OutPoints;
}

/** @brief Replaces existing instances with transforms at all calculated positions. */
void ULimenMeshInstanceBuilder::SpawnInstances()
{
	const TArray<FVector> Points = CalculatePoints();

	TArray<FTransform> Transforms;
	Transforms.Reserve(Points.Num());
	for (const FVector& Point : Points)
	{
		const FTransform InstanceTransform = FTransform(FRotator::ZeroRotator, Point, FVector::OneVector) * GetComponentTransform();
		Transforms.Push(InstanceTransform);
	}

	ClearInstances();

	InstanceIndices.Empty(Transforms.Num());
	InstanceIndices = AddInstances(Transforms, true, true);
}
