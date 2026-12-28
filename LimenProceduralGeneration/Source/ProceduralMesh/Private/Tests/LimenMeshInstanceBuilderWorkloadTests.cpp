// Copyright Face Software. All Rights Reserved.

// Performance and stress automation tests for ULimenMeshInstanceBuilder: fixed-seed scaling
// measurements (timings, allocation snapshots) and repeated build/destroy lifecycle cycles.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/LimenMeshInstanceBuilder.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "ProfilingDebugging/ResourceSize.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"
#include "../../../Tests/LimenProceduralMetrics.h"

namespace
{
	/** @brief RAII fixture creating and destroying a minimal transient test world. */
	struct FLimenMeshWorkloadWorld
	{
		/** @brief Transient game world used to host registered mesh components. */
		UWorld* World;

		/** @brief Creates a lightweight game world and makes it current. */
		FLimenMeshWorkloadWorld()
		{
			const UWorld::InitializationValues Values = UWorld::InitializationValues()
				.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
				.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			if (World) { GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World); }
		}

		/** @brief Destroys the world and its engine context. */
		~FLimenMeshWorkloadWorld()
		{
			if (World)
			{
				World->DestroyWorld(false);
				GEngine->DestroyWorldContext(World);
			}
		}
	};
}

// Baseline-only scaling measurements across seeds and grid sizes; reports timings, allocations and resource bytes.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenMeshScalingPerformanceTest, "LimenPerformance.ProceduralGeneration.Mesh.FixedSeedScaling",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter)

bool FLimenMeshScalingPerformanceTest::RunTest(const FString& Parameters)
{
	AddInfo(TEXT("Budget unconfigured: timings and allocation snapshots are observations, not pass/fail limits. GT block times cover point generation and registered component build submission, not GPU completion or frame hitches."));
	AddInfo(TEXT("Allocator/process snapshots are global net changes, not scoped allocation counts or peaks. Resource bytes are the component's exclusive resource-size estimate."));
	FLimenMeshWorkloadWorld Fixture;
	if (!TestNotNull(TEXT("Mesh workload world"), Fixture.World)) { return false; }
	TStrongObjectPtr<UStaticMesh> Mesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	if (!TestNotNull(TEXT("Engine cube mesh"), Mesh.Get())) { return false; }
	AActor* Owner = Fixture.World->SpawnActor<AActor>();
	if (!TestNotNull(TEXT("Mesh workload owner"), Owner)) { return false; }
	ULimenMeshInstanceBuilder* Builder = NewObject<ULimenMeshInstanceBuilder>(Owner);
	Owner->AddInstanceComponent(Builder);
	Builder->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Builder->SetStaticMesh(Mesh.Get());
	Builder->RegisterComponent();
	if (!TestTrue(TEXT("Workload component is registered"), Builder->IsRegistered())) { return false; }
	for (const int32 Seed : {12345, 54321, 104729})
	{
		for (const int32 Side : {4, 16, 32})
		{
			FRandomStream Random(Seed);
			Builder->GenerationParams.Origin = FVector(Random.FRandRange(-500, 500), Random.FRandRange(-500, 500), Random.FRandRange(-500, 500));
			Builder->GenerationParams.Length = Builder->GenerationParams.Origin + Mesh->GetBoundingBox().GetSize() * Side;
			Builder->InstanceAreaBoundingBox = FBox(Builder->GenerationParams.Origin, Builder->GenerationParams.Length);
			const int32 ExpectedCount = Side * Side * Side - (Side - 2) * (Side - 2) * (Side - 2);
			const FString Label = FString::Printf(TEXT("Mesh seed=%d side=%d expectedInstances=%d"), Seed, Side, ExpectedCount);
			const FLimenProceduralMemorySample Memory;
			double Start = FPlatformTime::Seconds();
			const TArray<FVector> Points = Builder->CalculatePoints();
			const double GenerateGTMs = (FPlatformTime::Seconds() - Start) * 1000.0;
			Start = FPlatformTime::Seconds();
			Builder->StartSpawningInstances();
			const double BuildGTMs = (FPlatformTime::Seconds() - Start) * 1000.0;
			TestEqual(TEXT("Generated shell size"), Points.Num(), ExpectedCount);
			TestEqual(TEXT("Registered build instance count"), Builder->GetInstanceCount(), ExpectedCount);
			TestEqual(TEXT("Registered build index count"), Builder->InstanceIndices.Num(), ExpectedCount);
			for (int32 Index = 0; Index < Points.Num(); ++Index)
			{
				FTransform Transform;
				if (!TestTrue(TEXT("Built transform readable"), Builder->GetInstanceTransform(Index, Transform, false))) { return false; }
				if (!TestTrue(TEXT("Built content matches generated point"), Transform.GetLocation().Equals(Points[Index]))) { return false; }
			}
			FResourceSizeEx ResourceSize(EResourceSizeMode::Exclusive);
			Builder->GetResourceSizeEx(ResourceSize);
			AddInfo(FString::Printf(TEXT("%s GenerateGTBlockMs=%.3f BuildGTBlockMs=%.3f PointArrayAllocatedBytes=%llu IndexArrayAllocatedBytes=%llu ComponentResourceBytes=%llu"),
				*Label, GenerateGTMs, BuildGTMs, static_cast<unsigned long long>(Points.GetAllocatedSize()),
				static_cast<unsigned long long>(Builder->InstanceIndices.GetAllocatedSize()), static_cast<unsigned long long>(ResourceSize.GetTotalMemoryBytes())));
			Memory.Report(*this, Label);
			Start = FPlatformTime::Seconds();
			Builder->ClearInstances();
			AddInfo(FString::Printf(TEXT("%s ClearGTBlockMs=%.3f"), *Label, (FPlatformTime::Seconds() - Start) * 1000.0));
			TestEqual(TEXT("Build resources can be cleared"), Builder->GetInstanceCount(), 0);
		}
	}
	return true;
}

// 64 cycles of seeded build/rebuild/empty/destroy; asserts component and owner GC recovery.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenMeshRepeatedLifecycleStressTest, "LimenStress.ProceduralGeneration.Mesh.RepeatedBuildDestroy",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::StressFilter)

bool FLimenMeshRepeatedLifecycleStressTest::RunTest(const FString& Parameters)
{
	FLimenMeshWorkloadWorld Fixture;
	if (!TestNotNull(TEXT("Mesh stress world"), Fixture.World)) { return false; }
	TStrongObjectPtr<UStaticMesh> Mesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	if (!TestNotNull(TEXT("Engine cube mesh"), Mesh.Get())) { return false; }
	const FLimenProceduralMemorySample Memory;
	for (int32 Cycle = 0; Cycle < 64; ++Cycle)
	{
		const int32 Seed = 1009 + Cycle * 7919;
		FRandomStream Random(Seed);
		const int32 Side = Random.RandRange(2, 12);
		AddInfo(FString::Printf(TEXT("Mesh lifecycle cycle=%d seed=%d side=%d"), Cycle, Seed, Side));
		AActor* Owner = Fixture.World->SpawnActor<AActor>();
		if (!TestNotNull(TEXT("Stress owner"), Owner)) { return false; }
		ULimenMeshInstanceBuilder* Builder = NewObject<ULimenMeshInstanceBuilder>(Owner);
		Owner->AddInstanceComponent(Builder);
		Builder->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Builder->SetStaticMesh(Mesh.Get());
		Builder->RegisterComponent();
		TestTrue(TEXT("Stress component is registered"), Builder->IsRegistered());
		Builder->GenerationParams.Length = Mesh->GetBoundingBox().GetSize() * Side;
		Builder->StartSpawningInstances();
		const int32 ExpectedCount = Side * Side * Side - (Side - 2) * (Side - 2) * (Side - 2);
		TestEqual(TEXT("Seeded build creates full shell"), Builder->GetInstanceCount(), ExpectedCount);
		Builder->StartSpawningInstances();
		TestEqual(TEXT("Repeated build replaces, not appends"), Builder->GetInstanceCount(), ExpectedCount);
		Builder->GenerationParams.Length = FVector::ZeroVector;
		Builder->StartSpawningInstances();
		TestEqual(TEXT("Empty regeneration recovers instances"), Builder->GetInstanceCount(), 0);
		TestTrue(TEXT("Empty regeneration recovers indices"), Builder->InstanceIndices.IsEmpty());
		Builder->GenerationParams.Length = Mesh->GetBoundingBox().GetSize() * 2;
		Builder->StartSpawningInstances();
		TestEqual(TEXT("Component remains usable after recovery"), Builder->GetInstanceCount(), 8);
		TWeakObjectPtr<ULimenMeshInstanceBuilder> WeakBuilder(Builder);
		TWeakObjectPtr<AActor> WeakOwner(Owner);
		Builder->DestroyComponent();
		TestFalse(TEXT("Destroy unregisters component"), Builder->IsRegistered());
		TestTrue(TEXT("Stress owner destroys successfully"), Owner->Destroy());
		CollectGarbage(RF_NoFlags);
		TestFalse(TEXT("GC reclaims component slot"), WeakBuilder.IsValid(true, true));
		TestFalse(TEXT("GC reclaims owner slot"), WeakOwner.IsValid(true, true));
	}
	Memory.Report(*this, TEXT("Mesh lifecycle stress recovery"));
	AddInfo(TEXT("64 fixed seeds; component/owner GC recovery is asserted. Allocator/process snapshots are informational, not an OS/GPU memory leak oracle. Budget unconfigured."));
	return true;
}

#endif