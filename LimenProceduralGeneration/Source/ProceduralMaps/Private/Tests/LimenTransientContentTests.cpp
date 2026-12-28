// Copyright Face Software. All Rights Reserved.

// Automation tests exercising the full transient content lifecycle: generate, build,
// destroy and unload of procedurally generated room actors, including failure recovery,
// scaling measurements and repeated teardown stress cycles.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/LimenAutomationTestCompat.h"
#include "Tests/LimenTransientContentTestTypes.h"
#include "Async/TaskGraphInterfaces.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/RunnableThread.h"
#include "ProfilingDebugging/ResourceSize.h"
#include "UObject/GarbageCollection.h"
#include "../../../Tests/LimenProceduralMetrics.h"

/** @brief Friend access helpers letting tests inspect the algorithm's worker thread and pending map. */
struct FLimenTransientContentTestAccess
{
	/** @brief Waits for the generation worker thread to finish, if one exists. */
	static void Join(ULimenMapAlgorithm* Algorithm)
	{
		if (Algorithm->MapGenerationThread) { Algorithm->MapGenerationThread->WaitForCompletion(); }
	}
	/** @return True if a generation worker thread handle is currently held. */
	static bool HasThread(ULimenMapAlgorithm* Algorithm) { return Algorithm->MapGenerationThread.IsValid(); }
	/** @return The map object created for the in-flight request, if any. */
	static ULimenProceduralMap* PendingMap(ULimenMapAlgorithm* Algorithm) { return Algorithm->GeneratedMap.Get(); }
};

namespace
{
	/** @brief Processes queued game-thread tasks so asynchronous generation results can be delivered. */
	void DrainContentTasks() { FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread); }

	/** @brief Counts valid actors owned by the procedural content builder in the world. */
	int32 CountOwnedContentActors(UWorld* World, AActor* Builder)
	{
		int32 Count = 0;
		for (TActorIterator<AActor> Actor(World); Actor; ++Actor)
		{
			if (IsValid(*Actor) && Actor->GetOwner() == Builder) { ++Count; }
		}
		return Count;
	}

	struct FLimenTransientContentFixture
	{
		/** @brief Transient world used to exercise generation and content building. */
		UWorld* World = nullptr;
		/** @brief Builder actor under test. */
		ALimenTransientContentBuilder* Builder = nullptr;
		/** @brief Generation settings retained for this fixture's lifetime. */
		TStrongObjectPtr<ULimenTransientContentParameters> Settings{NewObject<ULimenTransientContentParameters>(GetTransientPackage(), NAME_None, RF_Transient)};

		/** @brief Creates a transient world, builder, and map collection for room content tests. */
		FLimenTransientContentFixture()
		{
			const UWorld::InitializationValues Values = UWorld::InitializationValues()
				.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
				.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			if (!World) { return; }
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			Settings->Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			World->InitializeActorsForPlay(FURL());
			World->GetWorldSettings()->NotifyBeginPlay();
			FActorSpawnParameters Spawn;
			Spawn.ObjectFlags |= RF_Transient;
			Builder = World->SpawnActor<ALimenTransientContentBuilder>(Spawn);
			if (!Builder) { return; }
			FProceduralMapGroup Collection;
			Collection.GroupName = TEXT("TransientRooms");
			Collection.GroupMaps.Add(TSoftObjectPtr<UProceduralMapParameters>(Settings.Get()));
			Builder->AddMapCollection(MoveTemp(Collection));
		}

		/** @brief Destroys the builder and transient world, draining pending game-thread tasks first. */
		~FLimenTransientContentFixture()
		{
			if (IsValid(Builder)) { Builder->Destroy(); }
			DrainContentTasks();
			if (World)
			{
				World->EndPlay(EEndPlayReason::Quit);
				World->DestroyWorld(false);
				GEngine->DestroyWorldContext(World);
			}
		}

		/** @brief Verifies that the world, builder, mesh asset, and actor lifecycle are ready. */
		bool CheckReady(FAutomationTestBase& Test) const
		{
			return Test.TestNotNull(TEXT("Transient world"), World) && Test.TestNotNull(TEXT("Transient builder"), Builder) &&
				Test.TestNotNull(TEXT("Stock engine cube content"), Settings->Mesh.Get()) &&
				Test.TestTrue(TEXT("Builder participates in actor lifecycle"), Builder->HasActorBegunPlay());
		}
	};

	/** @brief Checks generated room actors, mesh shells, placement, ownership, and lifecycle state. */
	bool ValidateBuiltContent(FAutomationTestBase& Test, FLimenTransientContentFixture& Fixture, const FGuid& Id)
	{
		ALimenTransientContentBuilder* Builder = Fixture.Builder;
		const ULimenTransientContentMap* Map = Builder->GetMapData<ULimenTransientContentMap>(Id);
		if (!Test.TestNotNull(TEXT("Generated room data"), Map)) { return false; }
		const auto* Actors = Builder->Content.Find(Id);
		if (!Test.TestNotNull(TEXT("Built room actors"), Actors)) { return false; }
		bool bValid = Test.TestTrue(TEXT("Public build state is complete"), Builder->IsMapBuilt(Id));
		bValid &= Test.TestEqual(TEXT("Authored room count generated"), Map->RoomOrigins.Num(), Fixture.Settings->RoomCount);
		bValid &= Test.TestEqual(TEXT("One actor per generated room"), Actors->Num(), Fixture.Settings->RoomCount);
		bValid &= Test.TestEqual(TEXT("World contains exactly the authored content actors"), CountOwnedContentActors(Fixture.World, Builder), Fixture.Settings->RoomCount);
		bValid &= Test.TestNotNull(TEXT("Real manager created"), Builder->GetMapManager(Id));
		FRandomStream Expected(Fixture.Settings->Seed);
		const int32 Side = Fixture.Settings->RoomSide;
		const int32 ShellCount = Side * Side * Side - (Side - 2) * (Side - 2) * (Side - 2);
		const FVector MeshSize = Fixture.Settings->Mesh->GetBoundingBox().GetSize();
		for (int32 RoomIndex = 0; RoomIndex < Actors->Num(); ++RoomIndex)
		{
			AActor* Room = (*Actors)[RoomIndex].Get();
			if (!Test.TestNotNull(TEXT("Live room actor"), Room)) { return false; }
			const FVector ExpectedOrigin(RoomIndex * 10000.0, Expected.RandRange(-20, 20) * 100.0, 0);
			bValid &= Test.TestTrue(TEXT("Seeded actor placement"), Room->GetActorLocation().Equals(ExpectedOrigin));
			bValid &= Test.TestTrue(TEXT("Builder owns generated content"), Room->GetOwner() == Builder);
			ULimenTransientRoomMesh* Mesh = Room->FindComponentByClass<ULimenTransientRoomMesh>();
			if (!Test.TestNotNull(TEXT("Real procedural mesh component"), Mesh)) { return false; }
			bValid &= Test.TestTrue(TEXT("Built component registered with world"), Mesh->IsRegistered());
			bValid &= Test.TestTrue(TEXT("Selected content used"), Mesh->GetStaticMesh() == Fixture.Settings->Mesh);
			bValid &= Test.TestEqual(TEXT("Room shell content count"), Mesh->GetInstanceCount(), ShellCount);
			int32 Instance = 0;
			for (int32 X = 0; X < Side; ++X)
			{
				for (int32 Y = 0; Y < Side; ++Y)
				{
					for (int32 Z = 0; Z < Side; ++Z)
					{
						if (X != 0 && X != Side - 1 && Y != 0 && Y != Side - 1 && Z != 0 && Z != Side - 1) { continue; }
						FTransform Transform;
						if (!Mesh->GetInstanceTransform(Instance++, Transform, true) ||
							!Transform.GetLocation().Equals(ExpectedOrigin + FVector(X, Y, Z) * MeshSize))
						{
							Test.AddError(TEXT("Built world-space shell content differs from authored settings"));
							return false;
						}
					}
				}
			}
		}
		return bValid;
	}

	/** @brief Loads a map through the public builder API and waits for worker generation to finish. */
	bool GenerateContent(FAutomationTestBase& Test, FLimenTransientContentFixture& Fixture, FGuid& Id)
	{
		Id = Fixture.Builder->LoadMap(TEXT("TransientRooms"), 0);
		ULimenTransientContentAlgorithm* Algorithm = Fixture.Builder->GetMapAlgorithm<ULimenTransientContentAlgorithm>(Id);
		if (!Test.TestNotNull(TEXT("Public load starts configured algorithm"), Algorithm)) { return false; }
		FLimenTransientContentTestAccess::Join(Algorithm);
		DrainContentTasks();
		return Test.TestTrue(TEXT("Public load publishes generated map"), Fixture.Builder->IsMapLoaded(Id)) &&
			Test.TestTrue(TEXT("Generation executes on worker"), Algorithm->State->bOffGameThread.Load());
	}

	/** @brief Adds generated objects and spawned content to a weak-reference list for GC checks. */
	void TrackContent(ALimenTransientContentBuilder* Builder, const FGuid& Id, TArray<TWeakObjectPtr<UObject>>& Objects)
	{
		Objects.Add(Builder->GetMapAlgorithm(Id));
		Objects.Add(Builder->GetMapData(Id));
		Objects.Add(Builder->GetMapManager(Id));
		if (const auto* Actors = Builder->Content.Find(Id))
		{
			for (const TWeakObjectPtr<AActor>& Actor : *Actors)
			{
				Objects.Add(Actor.Get());
				Objects.Add(Actor->FindComponentByClass<ULimenTransientRoomMesh>());
			}
		}
	}
}

// Full generate/build/destroy/unload cycle: verifies content placement, lifecycle event order and GC reclamation.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTransientContentAcceptanceTest, "Limen.ProceduralGeneration.Maps.TransientContentGenerateBuildUnload",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenTransientContentAcceptanceTest::RunTest(const FString& Parameters)
{
	FLimenTransientContentFixture Fixture;
	if (!Fixture.CheckReady(*this)) { return false; }
	TArray<FString> Events;
	Fixture.Builder->GetOnMapBeginLoad().AddLambda([&](const FGuid&) { Events.Add(TEXT("BeginLoad")); });
	Fixture.Builder->GetOnMapFinishLoad().AddLambda([&](const FGuid&) { Events.Add(TEXT("FinishLoad")); });
	Fixture.Builder->GetOnMapFinishBuild().AddLambda([&](const FGuid&) { Events.Add(TEXT("FinishBuild")); });
	Fixture.Builder->GetOnMapFinishDestroy().AddLambda([&](const FGuid&) { Events.Add(TEXT("FinishDestroy")); });
	Fixture.Builder->GetOnMapFinishUnload().AddLambda([&](const FGuid&) { Events.Add(TEXT("FinishUnload")); });
	FGuid Id;
	if (!GenerateContent(*this, Fixture, Id)) { return false; }
	Fixture.Builder->BuildMap(Id);
	if (!ValidateBuiltContent(*this, Fixture, Id)) { return false; }
	TArray<TWeakObjectPtr<UObject>> Objects;
	TrackContent(Fixture.Builder, Id, Objects);
	Fixture.Builder->DestroyMap(Id);
	TestTrue(TEXT("Destroy removes built content registry"), Fixture.Builder->Content.IsEmpty());
	TestEqual(TEXT("Destroy removes live content from world"), CountOwnedContentActors(Fixture.World, Fixture.Builder), 0);
	TestFalse(TEXT("Destroy clears public built state"), Fixture.Builder->IsMapBuilt(Id));
	TestTrue(TEXT("Destroy preserves generated map until unload"), Fixture.Builder->IsMapLoaded(Id));
	Fixture.Builder->UnloadMap(Id);
	TestNull(TEXT("Unload releases data"), Fixture.Builder->GetMapData(Id));
	TestNull(TEXT("Unload releases algorithm"), Fixture.Builder->GetMapAlgorithm(Id));
	TestNull(TEXT("Unload releases parameters"), Fixture.Builder->GetMapGenerationParameters(Id));
	TestTrue(TEXT("Unload clears loaded enumeration"), Fixture.Builder->GetLoadedMapsData().IsEmpty());
	TestTrue(TEXT("Unload clears built enumeration"), Fixture.Builder->GetBuiltMapsData().IsEmpty());
	DrainContentTasks();
	CollectGarbage(RF_NoFlags);
	for (const TWeakObjectPtr<UObject>& Object : Objects) { TestFalse(TEXT("Unloaded generated content is reclaimed"), Object.IsValid(true, true)); }
	TestEqual(TEXT("Real lifecycle notifications"), FString::Join(Events, TEXT(",")), FString(TEXT("BeginLoad,FinishLoad,FinishBuild,FinishDestroy,FinishUnload")));
	return true;
}

// A builder that ends play and begins play again, as with level streaming, accepts operations again.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTransientContentRebeginPlayTest, "Limen.ProceduralGeneration.Maps.BeginPlayAfterEndPlayRestoresOperations",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenTransientContentRebeginPlayTest::RunTest(const FString& Parameters)
{
	FLimenTransientContentFixture Fixture;
	if (!Fixture.CheckReady(*this)) { return false; }
	Fixture.Builder->RouteEndPlay(EEndPlayReason::RemovedFromWorld);
	TestFalse(TEXT("Ended builder rejects loads"), Fixture.Builder->LoadMap(TEXT("TransientRooms"), 0).IsValid());
	Fixture.Builder->DispatchBeginPlay();
	FGuid Id;
	if (!GenerateContent(*this, Fixture, Id)) { return false; }
	Fixture.Builder->BuildMap(Id);
	if (!ValidateBuiltContent(*this, Fixture, Id)) { return false; }
	Fixture.Builder->DestroyMap(Id);
	Fixture.Builder->UnloadMap(Id);
	TestFalse(TEXT("Builder that began play again unloads maps"), Fixture.Builder->IsMapLoaded(Id));
	return true;
}

// A manager loading maps from its own BeginPlay cannot invalidate the instance being built.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTransientContentReentrantManagerTest, "Limen.ProceduralGeneration.Maps.ManagerBeginPlayCanLoadMaps",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenTransientContentReentrantManagerTest::RunTest(const FString& Parameters)
{
	FLimenTransientContentFixture Fixture;
	if (!Fixture.CheckReady(*this)) { return false; }
	FGuid Id;
	if (!GenerateContent(*this, Fixture, Id)) { return false; }
	Fixture.Settings->ManagerClass = ALimenReentrantMapManager::StaticClass();
	int32 Loaded = 0;
	ALimenReentrantMapManager::OnBeginPlay = [&]
	{
		// Enough new entries to force the builder's instance map to reallocate.
		for (int32 Index = 0; Index < 32; ++Index) { Loaded += Fixture.Builder->LoadMap(TEXT("TransientRooms"), 0).IsValid() ? 1 : 0; }
	};
	Fixture.Builder->BuildMap(Id);
	ALimenReentrantMapManager::OnBeginPlay = nullptr;
	TestEqual(TEXT("Manager BeginPlay loaded maps"), Loaded, 32);
	if (!ValidateBuiltContent(*this, Fixture, Id)) { return false; }
	TestNotNull(TEXT("Manager is stored on the built map"), Fixture.Builder->GetMapManager<ALimenReentrantMapManager>(Id));
	Fixture.Builder->DestroyMap(Id);
	return true;
}

// Build fails cleanly when the selected mesh is missing, then succeeds once the mesh is restored.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTransientContentMissingMeshTest, "Limen.ProceduralGeneration.Maps.TransientContentMissingMeshAndRetry",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenTransientContentMissingMeshTest::RunTest(const FString& Parameters)
{
	FLimenTransientContentFixture Fixture;
	if (!Fixture.CheckReady(*this)) { return false; }
	TStrongObjectPtr<UStaticMesh> SelectedMesh(Fixture.Settings->Mesh.Get());
	Fixture.Settings->Mesh = nullptr;
	FGuid Id;
	if (!GenerateContent(*this, Fixture, Id)) { return false; }
	Fixture.Builder->BuildMap(Id);
	TestFalse(TEXT("Missing content cannot produce built state"), Fixture.Builder->IsMapBuilt(Id));
	TestTrue(TEXT("Missing content preserves generation for retry"), Fixture.Builder->IsMapLoaded(Id));
	TestTrue(TEXT("Missing content creates no room actors"), Fixture.Builder->Content.IsEmpty());
	TestNull(TEXT("Failed content build releases manager"), Fixture.Builder->GetMapManager(Id));
	TestEqual(TEXT("Failed content build is not counted"), Fixture.Builder->GetMapsBuilt(), 0);
	Fixture.Settings->Mesh = SelectedMesh.Get();
	Fixture.Builder->BuildMap(Id);
	if (!ValidateBuiltContent(*this, Fixture, Id)) { return false; }
	TestEqual(TEXT("Restored content builds exactly once"), Fixture.Builder->GetMapsBuilt(), 1);
	Fixture.Builder->DestroyMap(Id);
	Fixture.Builder->UnloadMap(Id);
	TestTrue(TEXT("Recovered build unloads cleanly"), Fixture.Builder->Content.IsEmpty() && Fixture.Builder->GetLoadedMapsData().IsEmpty());
	return true;
}

// Baseline-only scaling measurements across seeds and room sizes; reports timings and memory deltas.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTransientContentPerformanceTest, "LimenPerformance.ProceduralGeneration.Maps.TransientContentScaling",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter)

bool FLimenTransientContentPerformanceTest::RunTest(const FString& Parameters)
{
	AddInfo(TEXT("Budget unconfigured: baseline-only measurement, no invented latency/allocation limits. GT block times are API measurements, not frame-hitch/GPU completion measurements. Allocator snapshots are global net counters, not scoped counts/peaks."));
	for (const int32 Seed : {12345, 54321, 104729})
	{
		for (int32 Scale = 0; Scale < 3; ++Scale)
		{
			CollectGarbage(RF_NoFlags);
			FLimenTransientContentFixture Fixture;
			if (!Fixture.CheckReady(*this)) { return false; }
			Fixture.Settings->Seed = Seed;
			Fixture.Settings->RoomCount = Scale == 0 ? 1 : Scale == 1 ? 8 : 32;
			Fixture.Settings->RoomSide = Scale == 0 ? 3 : Scale == 1 ? 6 : 12;
			const FString Label = FString::Printf(TEXT("Content seed=%d rooms=%d side=%d"), Seed, Fixture.Settings->RoomCount, Fixture.Settings->RoomSide);
			const FLimenProceduralMemorySample Memory;
			double Start = FPlatformTime::Seconds();
			const FGuid Id = Fixture.Builder->LoadMap(TEXT("TransientRooms"), 0);
			const double DispatchGTMs = (FPlatformTime::Seconds() - Start) * 1000.0;
			ULimenTransientContentAlgorithm* Algorithm = Fixture.Builder->GetMapAlgorithm<ULimenTransientContentAlgorithm>(Id);
			if (!TestNotNull(TEXT("Scaling algorithm"), Algorithm)) { return false; }
			Start = FPlatformTime::Seconds();
			FLimenTransientContentTestAccess::Join(Algorithm);
			const double JoinGTMs = (FPlatformTime::Seconds() - Start) * 1000.0;
			Start = FPlatformTime::Seconds();
			DrainContentTasks();
			const double CompleteGTMs = (FPlatformTime::Seconds() - Start) * 1000.0;
			if (!TestTrue(TEXT("Scaling load completes"), Fixture.Builder->IsMapLoaded(Id))) { return false; }
			Start = FPlatformTime::Seconds();
			Fixture.Builder->BuildMap(Id);
			const double BuildGTMs = (FPlatformTime::Seconds() - Start) * 1000.0;
			if (!ValidateBuiltContent(*this, Fixture, Id)) { return false; }
			SIZE_T MeshResourceBytes = 0;
			for (const TWeakObjectPtr<AActor>& Actor : Fixture.Builder->Content.FindChecked(Id))
			{
				FResourceSizeEx Size(EResourceSizeMode::Exclusive);
				Actor->FindComponentByClass<ULimenTransientRoomMesh>()->GetResourceSizeEx(Size);
				MeshResourceBytes += Size.GetTotalMemoryBytes();
			}
			const SIZE_T MapBytes = Fixture.Builder->GetMapData<ULimenTransientContentMap>(Id)->RoomOrigins.GetAllocatedSize();
			AddInfo(FString::Printf(TEXT("%s DispatchGTBlockMs=%.3f JoinGTBlockMs=%.3f CompleteGTBlockMs=%.3f GenerateWorkerMs=%.3f BuildGTBlockMs=%.3f MapPayloadAllocatedBytes=%llu MeshResourceBytes=%llu"),
				*Label, DispatchGTMs, JoinGTMs, CompleteGTMs, Algorithm->GenerationSeconds * 1000.0, BuildGTMs,
				static_cast<unsigned long long>(MapBytes), static_cast<unsigned long long>(MeshResourceBytes)));
			Memory.Report(*this, Label + TEXT(" built"));
			Start = FPlatformTime::Seconds();
			Fixture.Builder->DestroyMap(Id);
			const double DestroyGTMs = (FPlatformTime::Seconds() - Start) * 1000.0;
			Start = FPlatformTime::Seconds();
			Fixture.Builder->UnloadMap(Id);
			const double UnloadGTMs = (FPlatformTime::Seconds() - Start) * 1000.0;
			AddInfo(FString::Printf(TEXT("%s DestroyGTBlockMs=%.3f UnloadGTBlockMs=%.3f"), *Label, DestroyGTMs, UnloadGTMs));
			TestTrue(TEXT("Scaling cycle releases map and actor registries"), Fixture.Builder->GetLoadedMapsData().IsEmpty() && Fixture.Builder->Content.IsEmpty());
		}
	}
	return true;
}

// 64 cycles of full lifecycle plus teardown with active/queued generation; asserts UObject and thread recovery.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTransientContentLifecycleStressTest, "LimenStress.ProceduralGeneration.Maps.TransientContentLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::StressFilter)

bool FLimenTransientContentLifecycleStressTest::RunTest(const FString& Parameters)
{
	const FLimenProceduralMemorySample Memory;
	for (int32 Cycle = 0; Cycle < 64; ++Cycle)
	{
		TArray<TWeakObjectPtr<UObject>> Retired;
		TWeakPtr<FLimenAlgorithmThreadState, ESPMode::ThreadSafe> WeakState;
		{
			int32 Loaded = 0;
			FLimenTransientContentFixture Fixture;
			if (!Fixture.CheckReady(*this)) { return false; }
			Fixture.Settings->Seed = 1009 + Cycle * 7919;
			Fixture.Settings->RoomCount = 1 + Cycle % 4;
			Fixture.Settings->RoomSide = 2 + Cycle % 4;
			AddInfo(FString::Printf(TEXT("Content lifecycle cycle=%d seed=%d"), Cycle, Fixture.Settings->Seed));
			Retired.Add(Fixture.Settings.Get());
			Retired.Add(Fixture.Builder);
			Fixture.Builder->GetOnMapFinishLoad().AddLambda([&](const FGuid&) { ++Loaded; });
			FGuid Id;
			if (!GenerateContent(*this, Fixture, Id)) { return false; }
			Fixture.Builder->BuildMap(Id);
			if (!ValidateBuiltContent(*this, Fixture, Id)) { return false; }
			TrackContent(Fixture.Builder, Id, Retired);
			Fixture.Builder->DestroyMap(Id);
			Fixture.Builder->UnloadMap(Id);
			TestTrue(TEXT("Cycle recovers generated content"), Fixture.Builder->Content.IsEmpty() && Fixture.Builder->GetLoadedMapsData().IsEmpty());
			TestEqual(TEXT("Cycle removes live content from world"), CountOwnedContentActors(Fixture.World, Fixture.Builder), 0);

			FGuid BuiltId;
			if (!GenerateContent(*this, Fixture, BuiltId)) { return false; }
			Fixture.Builder->BuildMap(BuiltId);
			if (!ValidateBuiltContent(*this, Fixture, BuiltId)) { return false; }
			TrackContent(Fixture.Builder, BuiltId, Retired);

			Fixture.Settings->bWaitForCancellation = Cycle % 2 == 0;
			const FGuid PendingId = Fixture.Builder->LoadMap(TEXT("TransientRooms"), 0);
			ULimenTransientContentAlgorithm* Algorithm = Fixture.Builder->GetMapAlgorithm<ULimenTransientContentAlgorithm>(PendingId);
			if (!TestNotNull(TEXT("Teardown generation algorithm"), Algorithm)) { return false; }
			Retired.Add(Algorithm);
			Retired.Add(FLimenTransientContentTestAccess::PendingMap(Algorithm));
			WeakState = Algorithm->State;
			if (Fixture.Settings->bWaitForCancellation)
			{
				if (!TestTrue(TEXT("Real map worker reaches active gate"), Algorithm->State->Started->Wait(5000))) { return false; }
			}
			else { FLimenTransientContentTestAccess::Join(Algorithm); }
			TestTrue(TEXT("Destroy builder routes real EndPlay"), Fixture.Builder->Destroy());
			TestFalse(TEXT("EndPlay releases worker handle"), FLimenTransientContentTestAccess::HasThread(Algorithm));
			TestTrue(TEXT("EndPlay joins worker"), Algorithm->State->bFinished.Load());
			TestFalse(TEXT("Worker does not rely on timeout"), Algorithm->State->bTimedOut.Load());
			if (Fixture.Settings->bWaitForCancellation) { TestTrue(TEXT("EndPlay requests cancellation"), Algorithm->State->bObservedCancellation.Load()); }
			DrainContentTasks();
			TestEqual(TEXT("Teardown suppresses active and queued stale loads"), Loaded, 2);
			TestFalse(TEXT("Stale load cannot restore retired map"), Fixture.Builder->IsMapLoaded(PendingId));
			TestTrue(TEXT("EndPlay clears built actors and all map registries"), Fixture.Builder->Content.IsEmpty() &&
				Fixture.Builder->GetLoadedMapsData().IsEmpty() && Fixture.Builder->GetBuiltMapsData().IsEmpty());
			TestEqual(TEXT("EndPlay removes live content from world"), CountOwnedContentActors(Fixture.World, Fixture.Builder), 0);
		}
		CollectGarbage(RF_NoFlags);
		for (const TWeakObjectPtr<UObject>& Object : Retired) { TestFalse(TEXT("Cycle reclaims settings, algorithms, maps, managers and actors"), Object.IsValid(true, true)); }
		TestFalse(TEXT("Cycle releases shared worker state and pooled events"), WeakState.IsValid());
	}
	Memory.Report(*this, TEXT("Transient content lifecycle recovery"));
	AddInfo(TEXT("64 fixed seeds: full generate/build/destroy/unload, then built content plus alternating active/queued generation at teardown. UObject/thread/state recovery asserted; OS/GPU caches are not expected to return to an arbitrary byte budget. Budget unconfigured."));
	return true;
}

#endif