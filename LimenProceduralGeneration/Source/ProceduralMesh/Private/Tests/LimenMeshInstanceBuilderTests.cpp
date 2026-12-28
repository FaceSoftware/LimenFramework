// Copyright Face Software. All Rights Reserved.

// Automation tests for ULimenMeshInstanceBuilder: boundary shell grid generation,
// regeneration/replacement behavior and invalid geometry rejection.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/LimenMeshInstanceBuilder.h"
#include "Engine/StaticMesh.h"

// Verifies the generated points form exactly the boundary shell of a 3x3x3 grid, offset correctly.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenMeshGridTest, "Limen.ProceduralGeneration.Mesh.BoundaryGrid",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenMeshGridTest::RunTest(const FString& Parameters)
{
	ULimenMeshInstanceBuilder* Builder = NewObject<ULimenMeshInstanceBuilder>();
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!TestNotNull(TEXT("Engine cube mesh"), Mesh)) { return false; }
	Builder->SetStaticMesh(Mesh);
	const FVector MeshSize = Mesh->GetBoundingBox().GetSize();
	Builder->GenerationParams.MeshOffset = FVector(2, 3, 4);
	const FVector Step = MeshSize + Builder->GenerationParams.MeshOffset;
	const FVector Origin(11, 23, 37);
	Builder->InstanceAreaBoundingBox = FBox(Origin, Origin + Step * 3);
	const TArray<FVector> Points = Builder->CalculatePoints();
	TestEqual(TEXT("3x3x3 shell excludes only center"), Points.Num(), 26);
	for (int32 X = 0; X < 3; ++X)
	{
		for (int32 Y = 0; Y < 3; ++Y)
		{
			for (int32 Z = 0; Z < 3; ++Z)
			{
				const FVector Expected = Origin + FVector(X, Y, Z) * Step + Builder->GenerationParams.MeshOffset;
				const bool bBoundary = X != 1 || Y != 1 || Z != 1;
				TestEqual(TEXT("Translated grid contains exactly boundary points"), Points.Contains(Expected), bBoundary);
			}
		}
	}
	return true;
}

// Regeneration replaces all previous instances; verifies counts, indices and world-space transforms.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenMeshRegenerationTest, "Limen.ProceduralGeneration.Mesh.Regeneration",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenMeshRegenerationTest::RunTest(const FString& Parameters)
{
	ULimenMeshInstanceBuilder* Builder = NewObject<ULimenMeshInstanceBuilder>();
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!TestNotNull(TEXT("Engine cube mesh"), Mesh)) { return false; }
	Builder->SetStaticMesh(Mesh);
	Builder->GenerationParams.Length = Mesh->GetBoundingBox().GetSize() * 3;
	Builder->SetWorldTransform(FTransform(FRotator(0, 90, 0), FVector(1000, 2000, 3000), FVector(2)));
	Builder->StartSpawningInstances();
	TestEqual(TEXT("Initial shell instance count"), Builder->GetInstanceCount(), 26);
	Builder->StartSpawningInstances();
	TestEqual(TEXT("Regeneration replaces all previous instances"), Builder->GetInstanceCount(), 26);
	TestEqual(TEXT("Returned indices cover generated instances"), Builder->InstanceIndices.Num(), 26);
	for (int32 Index = 0; Index < Builder->GetInstanceCount(); ++Index)
	{
		FTransform LocalTransform;
		TestTrue(TEXT("Generated instance can be read"), Builder->GetInstanceTransform(Index, LocalTransform, false));
		TestTrue(TEXT("World-space submission preserves unit local scale"), LocalTransform.GetScale3D().Equals(FVector::OneVector));
	}
	Builder->GenerationParams.Length = Mesh->GetBoundingBox().GetSize() * 2;
	Builder->StartSpawningInstances();
	TestEqual(TEXT("Smaller generation replaces the previous shell"), Builder->GetInstanceCount(), 8);
	TestEqual(TEXT("Returned indices shrink with generation"), Builder->InstanceIndices.Num(), 8);
	for (int32 Index = 0; Index < Builder->InstanceIndices.Num(); ++Index)
	{
		TestEqual(TEXT("Replacement indices reference the new instances"), Builder->InstanceIndices[Index], Index);
	}
	Builder->GenerationParams.Length = Mesh->GetBoundingBox().GetSize() * 3;
	Builder->StartSpawningInstances();
	TestEqual(TEXT("Larger generation replaces the smaller shell"), Builder->GetInstanceCount(), 26);
	Builder->GenerationParams.Length = FVector::ZeroVector;
	Builder->StartSpawningInstances();
	TestEqual(TEXT("Empty generation removes all old instances"), Builder->GetInstanceCount(), 0);
	TestTrue(TEXT("Empty generation clears returned indices"), Builder->InstanceIndices.IsEmpty());
	return true;
}

// Missing mesh, zero/negative spacing and invalid boxes are rejected without generating points.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenMeshInvalidGeometryTest, "Limen.ProceduralGeneration.Mesh.InvalidGeometry",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenMeshInvalidGeometryTest::RunTest(const FString& Parameters)
{
	ULimenMeshInstanceBuilder* Builder = NewObject<ULimenMeshInstanceBuilder>();
	Builder->StartSpawningInstances();
	TestEqual(TEXT("Missing mesh is a no-op"), Builder->GetInstanceCount(), 0);
	TestTrue(TEXT("Missing mesh produces no points"), Builder->CalculatePoints().IsEmpty());
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!TestNotNull(TEXT("Engine cube mesh"), Mesh)) { return false; }
	Builder->SetStaticMesh(Mesh);
	Builder->InstanceAreaBoundingBox = FBox(FVector::ZeroVector, FVector(300));
	Builder->GenerationParams.MeshOffset = -Mesh->GetBoundingBox().GetSize();
	TestTrue(TEXT("Zero spacing is rejected without dividing by zero"), Builder->CalculatePoints().IsEmpty());
	Builder->GenerationParams.MeshOffset *= 2;
	TestTrue(TEXT("Negative spacing is rejected"), Builder->CalculatePoints().IsEmpty());
	Builder->GenerationParams.MeshOffset = FVector::ZeroVector;
	Builder->InstanceAreaBoundingBox = FBox(ForceInit);
	TestTrue(TEXT("Invalid generation box is rejected"), Builder->CalculatePoints().IsEmpty());
	return true;
}

#endif