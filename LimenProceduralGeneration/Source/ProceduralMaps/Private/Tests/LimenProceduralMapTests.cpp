// Copyright Face Software. All Rights Reserved.

// Automation tests for the ALimenProceduralMapBuilder lifecycle: collections, load/build/
// destroy/unload transitions, notification ordering, stale callback rejection and teardown.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Containers/Ticker.h"
#include "Tests/LimenAutomationTestCompat.h"
#include "Tests/LimenProceduralMapTestTypes.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

namespace
{
	/** @brief RAII fixture creating and destroying a minimal transient test world. */
	struct FLimenProceduralTestWorld
	{
		/** @brief Transient game world used by lifecycle automation tests. */
		UWorld* World;

		/** @brief Creates a lightweight game world and makes it current. */
		FLimenProceduralTestWorld()
		{
			const UWorld::InitializationValues Values = UWorld::InitializationValues()
				.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
				.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			if (World) { GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World); }
		}

		/** @brief Destroys the world and its engine context. */
		~FLimenProceduralTestWorld()
		{
			if (World)
			{
				World->DestroyWorld(false);
				GEngine->DestroyWorldContext(World);
			}
		}
	};
}

// Verifies collection registration, map existence checks and clearing behavior.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapCollectionsTest, "Limen.ProceduralGeneration.Maps.Collections",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapCollectionsTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }

	FProceduralMapGroup Group;
	Group.GroupName = TEXT("Rooms");
	Group.GroupMaps.SetNum(2);
	Builder->AddMapCollection(Group);
	FProceduralMapGroup EmptyGroup;
	EmptyGroup.GroupName = TEXT("Empty");
	Builder->AddMapCollection(MoveTemp(EmptyGroup));
	TestEqual(TEXT("Named collection count"), Builder->GetCollectionMapCount(TEXT("Rooms")), 2);
	TestEqual(TEXT("Empty collection count"), Builder->GetCollectionMapCount(TEXT("Empty")), 0);
	TestTrue(TEXT("First map exists"), Builder->DoesMapExist(TEXT("Rooms"), 0));
	TestTrue(TEXT("Last map exists"), Builder->DoesMapExist(TEXT("Rooms"), 1));
	TestFalse(TEXT("Negative index rejected"), Builder->DoesMapExist(TEXT("Rooms"), -1));
	TestFalse(TEXT("Past-end index rejected"), Builder->DoesMapExist(TEXT("Rooms"), 2));
	TestFalse(TEXT("Empty group has no map"), Builder->DoesMapExist(TEXT("Empty"), 0));
	TestFalse(TEXT("Unknown group has no map"), Builder->DoesMapExist(TEXT("Missing"), 0));
	TestEqual(TEXT("Unknown collection count is zero"), Builder->GetCollectionMapCount(TEXT("Missing")), 0);
	Builder->ClearMapCollection();
	TestFalse(TEXT("Clear removes collections"), Builder->DoesMapExist(TEXT("Rooms"), 0));
	TestEqual(TEXT("Cleared collection count is zero"), Builder->GetCollectionMapCount(TEXT("Rooms")), 0);
	return true;
}

// Exercises the full load/build/destroy/unload lifecycle with deterministic seeded state and event ordering.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapLifecycleTest, "Limen.ProceduralGeneration.Maps.LifecycleAndNotifications",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapLifecycleTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }
	const FGuid MapId(1, 2, 3, 4);
	TestFalse(TEXT("Unknown map is not loaded"), Builder->IsMapLoaded(MapId));
	TestFalse(TEXT("Unknown map is not built"), Builder->IsMapBuilt(MapId));
	TestNull(TEXT("Unknown map has no manager"), Builder->GetMapManager(MapId));
	TestNull(TEXT("Unknown map has no algorithm"), Builder->GetMapAlgorithm(MapId));
	TestNull(TEXT("Unknown map has no parameters"), Builder->GetMapGenerationParameters(MapId));
	TestNull(TEXT("Unknown map has no data"), Builder->GetMapData(MapId));
	TestEqual(TEXT("No maps built initially"), Builder->GetMapsBuilt(), 0);

	// Seed the load result directly: asynchronous generation is outside this deterministic lifecycle test.
	ALimenProceduralMapBuilder::FMapInstance& Instance = Builder->MapInstances.Add(
		MapId, ALimenProceduralMapBuilder::FMapInstance(NAME_None, 0));
	Instance.MapParameters = TStrongObjectPtr<UProceduralMapParameters>(NewObject<UProceduralMapParameters>(Builder));
	ULimenAutomationProceduralMap* Map = NewObject<ULimenAutomationProceduralMap>(Builder);
	Builder->MapFinishLoad(MapId, Map);
	TestTrue(TEXT("Load completion marks loaded"), Builder->IsMapLoaded(MapId));
	TestEqual(TEXT("Loaded data contains one map"), Builder->GetLoadedMapsData().Num(), 1);
	TestTrue(TEXT("Loaded map is the supplied map"), Builder->GetMapData(MapId) == Map);
	TestTrue(TEXT("No built data before build"), Builder->GetBuiltMapsData().IsEmpty());

	TArray<FString> Events;
	Builder->GetOnMapBeginBuild().AddLambda([&](const FGuid& Id) { Events.Add(TEXT("BeginBuild")); TestTrue(TEXT("Begin build id"), Id == MapId); });
	Builder->GetOnMapFinishBuild().AddLambda([&](const FGuid&) { Events.Add(TEXT("FinishBuild")); });
	Builder->GetOnMapBeginDestroy().AddLambda([&](const FGuid&) { Events.Add(TEXT("BeginDestroy")); });
	Builder->GetOnMapFinishDestroy().AddLambda([&](const FGuid&) { Events.Add(TEXT("FinishDestroy")); });
	Builder->GetOnMapBeginUnload().AddLambda([&](const FGuid&) { Events.Add(TEXT("BeginUnload")); });
	Builder->GetOnMapFinishUnload().AddLambda([&](const FGuid&) { Events.Add(TEXT("FinishUnload")); });
	Builder->BuildMap(MapId);
	TestTrue(TEXT("Build completion marks built"), Builder->IsMapBuilt(MapId));
	TestEqual(TEXT("Built data contains one map"), Builder->GetBuiltMapsData().Num(), 1);
	TestEqual(TEXT("Build count increments"), Builder->GetMapsBuilt(), 1);
	ALimenProceduralMapManager* Manager = Builder->GetMapManager(MapId);
	if (!TestNotNull(TEXT("Build creates manager"), Manager)) { return false; }
	Manager->NotifyMapEntered();
	Manager->NotifyMapComplete();
	TestEqual(TEXT("Live builder receives entered notification"), Builder->EnteredCount, 1);
	TestEqual(TEXT("Live builder receives complete notification"), Builder->CompleteCount, 1);
	TestTrue(TEXT("Entered notification carries map id"), Builder->EnteredMapId == MapId);
	TestTrue(TEXT("Complete notification carries map id"), Builder->CompleteMapId == MapId);

	auto EnteredDelegate = Manager->GetMapEnteredDelegate();
	auto CompleteDelegate = Manager->GetMapCompleteDelegate();
	Builder->DestroyMap(MapId);
	TestFalse(TEXT("Destroy clears built state"), Builder->IsMapBuilt(MapId));
	TestTrue(TEXT("Destroy preserves loaded state"), Builder->IsMapLoaded(MapId));
	TestTrue(TEXT("Destroy clears built data"), Builder->GetBuiltMapsData().IsEmpty());
	TestNull(TEXT("Destroy releases manager"), Builder->GetMapManager(MapId));
	Builder->UnloadMap(MapId);
	TestFalse(TEXT("Unload clears loaded state"), Builder->IsMapLoaded(MapId));
	TestNull(TEXT("Unload releases data"), Builder->GetMapData(MapId));
	TestNull(TEXT("Unload releases parameters"), Builder->GetMapGenerationParameters(MapId));
	TestTrue(TEXT("Unload clears loaded data"), Builder->GetLoadedMapsData().IsEmpty());
	TestEqual(TEXT("Build count is cumulative"), Builder->GetMapsBuilt(), 1);
	TestEqual(TEXT("Lifecycle events are ordered"), FString::Join(Events, TEXT(",")),
		FString(TEXT("BeginBuild,FinishBuild,BeginDestroy,FinishDestroy,BeginUnload,FinishUnload")));
	TWeakObjectPtr<ALimenAutomationMapBuilder> WeakBuilder(Builder);
	TestTrue(TEXT("Builder can be destroyed"), Builder->Destroy());
	TestFalse(TEXT("Destroyed builder is no longer a valid notification target"), WeakBuilder.IsValid());
	EnteredDelegate.Broadcast();
	CompleteDelegate.Broadcast();
	return true;
}

/** @brief Friend access helpers letting tests seed map state and drive internal transitions directly. */
struct FLimenProceduralMapTestAccess
{
	/** @brief Seeds a loaded map instance with parameters and generated data; returns the map. */
	static ULimenAutomationProceduralMap* SeedLoaded(ALimenAutomationMapBuilder* Builder, const FGuid& MapId)
	{
		ALimenProceduralMapBuilder::FMapInstance& Instance = Builder->MapInstances.Add(
			MapId, ALimenProceduralMapBuilder::FMapInstance(NAME_None, 0));
		Instance.MapParameters = TStrongObjectPtr<UProceduralMapParameters>(NewObject<UProceduralMapParameters>(Builder));
		ULimenAutomationProceduralMap* Map = NewObject<ULimenAutomationProceduralMap>(Builder);
		Builder->MapFinishLoad(MapId, Map);
		return Map;
	}

	/** @brief Delivers a generation result to the builder as if the algorithm finished. */
	static void FinishGeneration(ALimenAutomationMapBuilder* Builder, bool bSuccess, const FGuid& MapId, ULimenProceduralMap* Map)
	{
		Builder->AlgorithmFinish(bSuccess, MapId, Map);
	}

	/** @brief Seeds a map instance in the loading (not yet loaded) state. */
	static void SeedLoading(ALimenAutomationMapBuilder* Builder, const FGuid& MapId)
	{
		Builder->MapInstances.Add(MapId, ALimenProceduralMapBuilder::FMapInstance(NAME_None, 0));
	}

	/** @brief Triggers the builder's EndPlay path directly. */
	static void EndPlay(ALimenAutomationMapBuilder* Builder)
	{
		Builder->EndPlay(EEndPlayReason::RemovedFromWorld);
	}
};

// A failed build releases the manager without losing loaded data, and a retry can succeed.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapBuildFailureTest, "Limen.ProceduralGeneration.Maps.FailedBuildReleasesManagerAndRetries",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapBuildFailureTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }
	const FGuid MapId = FGuid::NewGuid();
	ULimenProceduralMap* Map = FLimenProceduralMapTestAccess::SeedLoaded(Builder, MapId);
	Builder->bDeferBuild = true;
	int32 Finished = 0;
	Builder->GetOnMapFinishBuild().AddLambda([&](const FGuid&) { ++Finished; });
	Builder->BuildMap(MapId);
	TWeakObjectPtr<ALimenProceduralMapManager> FailedManager(Builder->GetMapManager(MapId));
	if (!TestTrue(TEXT("Build allocates a manager"), FailedManager.IsValid()) ||
		!TestEqual(TEXT("One pending build"), Builder->BuildCallbacks.Num(), 1)) { return false; }
	Builder->BuildCallbacks[0](false, Map);
	TestTrue(TEXT("Failure preserves loaded map"), Builder->IsMapLoaded(MapId));
	TestFalse(TEXT("Failure does not mark built"), Builder->IsMapBuilt(MapId));
	TestNull(TEXT("Failure releases the manager"), Builder->GetMapManager(MapId));
	TestFalse(TEXT("Failure destroys manager actor"), FailedManager.IsValid());
	TestEqual(TEXT("Failure does not emit success"), Finished, 0);
	TestEqual(TEXT("Failure does not increment build count"), Builder->GetMapsBuilt(), 0);
	Builder->BuildMap(MapId);
	if (!TestEqual(TEXT("Retry starts a new build"), Builder->BuildCallbacks.Num(), 2)) { return false; }
	Builder->BuildCallbacks[1](true, Map);
	TestTrue(TEXT("Retry succeeds"), Builder->IsMapBuilt(MapId));
	TestEqual(TEXT("Only retry emits success"), Finished, 1);
	TestEqual(TEXT("Only retry increments build count"), Builder->GetMapsBuilt(), 1);
	return true;
}

// Overlapping build requests are rejected while one is already in flight.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapDuplicateBuildTest, "Limen.ProceduralGeneration.Maps.RejectsOverlappingBuilds",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapDuplicateBuildTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }
	const FGuid MapId = FGuid::NewGuid();
	FLimenProceduralMapTestAccess::SeedLoaded(Builder, MapId);
	Builder->bDeferBuild = true;
	int32 Began = 0;
	Builder->GetOnMapBeginBuild().AddLambda([&](const FGuid&) { ++Began; });
	Builder->BuildMap(MapId);
	ALimenProceduralMapManager* FirstManager = Builder->GetMapManager(MapId);
	Builder->BuildMap(MapId);
	TestEqual(TEXT("Overlapping build is not dispatched"), Builder->BuildRequestCount, 1);
	TestEqual(TEXT("Overlapping build emits no begin event"), Began, 1);
	TestTrue(TEXT("Overlapping build preserves manager identity"), Builder->GetMapManager(MapId) == FirstManager);
	TestFalse(TEXT("Deferred build is not complete"), Builder->IsMapBuilt(MapId));
	TestEqual(TEXT("Deferred build is not counted"), Builder->GetMapsBuilt(), 0);
	return true;
}

// A late generation failure cannot erase or replace an already-loaded map instance.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapStaleGenerationTest, "Limen.ProceduralGeneration.Maps.StaleGenerationFailurePreservesLoadedMap",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapStaleGenerationTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }
	const FGuid MapId = FGuid::NewGuid();
	ULimenProceduralMap* Map = FLimenProceduralMapTestAccess::SeedLoaded(Builder, MapId);
	int32 Finished = 0;
	Builder->GetOnMapFinishLoad().AddLambda([&](const FGuid&) { ++Finished; });
	FLimenProceduralMapTestAccess::FinishGeneration(Builder, false, MapId, nullptr);
	TestTrue(TEXT("Late generation failure cannot erase a loaded instance"), Builder->IsMapLoaded(MapId));
	TestTrue(TEXT("Late generation failure preserves data identity"), Builder->GetMapData(MapId) == Map);
	TestNotNull(TEXT("Late generation failure preserves parameters"), Builder->GetMapGenerationParameters(MapId));
	TestEqual(TEXT("Late generation failure emits no success"), Finished, 0);
	return true;
}

// Notifications from destroyed or replaced managers are ignored by the builder.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapRetiredManagerTest, "Limen.ProceduralGeneration.Maps.RetiredManagerNotificationsIgnored",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapRetiredManagerTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }
	const FGuid MapId = FGuid::NewGuid();
	FLimenProceduralMapTestAccess::SeedLoaded(Builder, MapId);
	Builder->BuildMap(MapId);
	ALimenProceduralMapManager* Manager = Builder->GetMapManager(MapId);
	if (!TestNotNull(TEXT("Built manager"), Manager)) { return false; }
	auto Entered = Manager->GetMapEnteredDelegate();
	auto Complete = Manager->GetMapCompleteDelegate();
	Builder->DestroyMap(MapId);
	Entered.Broadcast();
	Complete.Broadcast();
	TestEqual(TEXT("Destroyed manager cannot notify entered"), Builder->EnteredCount, 0);
	TestEqual(TEXT("Destroyed manager cannot notify complete"), Builder->CompleteCount, 0);
	Builder->BuildMap(MapId);
	Entered.Broadcast();
	Complete.Broadcast();
	TestEqual(TEXT("Old manager cannot notify a rebuilt map"), Builder->EnteredCount, 0);
	TestEqual(TEXT("Old manager cannot complete a rebuilt map"), Builder->CompleteCount, 0);
	ALimenProceduralMapManager* Replacement = Builder->GetMapManager(MapId);
	if (!TestNotNull(TEXT("Replacement manager"), Replacement)) { return false; }
	Replacement->NotifyMapEntered();
	Replacement->NotifyMapComplete();
	TestEqual(TEXT("Replacement manager still notifies entered"), Builder->EnteredCount, 1);
	TestEqual(TEXT("Replacement manager still notifies complete"), Builder->CompleteCount, 1);
	return true;
}

// EndPlay destroys all manager actors and clears every map registry.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapTeardownTest, "Limen.ProceduralGeneration.Maps.EndPlayDestroysManagers",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapTeardownTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }
	const FGuid BuiltId = FGuid::NewGuid();
	const FGuid PendingId = FGuid::NewGuid();
	FLimenProceduralMapTestAccess::SeedLoaded(Builder, BuiltId);
	FLimenProceduralMapTestAccess::SeedLoaded(Builder, PendingId);
	Builder->BuildMap(BuiltId);
	Builder->bDeferBuild = true;
	Builder->BuildMap(PendingId);
	TWeakObjectPtr<ALimenProceduralMapManager> BuiltManager(Builder->GetMapManager(BuiltId));
	TWeakObjectPtr<ALimenProceduralMapManager> PendingManager(Builder->GetMapManager(PendingId));
	if (!TestTrue(TEXT("Built manager exists"), BuiltManager.IsValid()) ||
		!TestTrue(TEXT("Pending manager exists"), PendingManager.IsValid())) { return false; }
	auto Entered = BuiltManager->GetMapEnteredDelegate();
	auto Complete = BuiltManager->GetMapCompleteDelegate();
	FLimenProceduralMapTestAccess::EndPlay(Builder);
	TestFalse(TEXT("EndPlay destroys built manager actor"), BuiltManager.IsValid());
	TestFalse(TEXT("EndPlay destroys pending manager actor"), PendingManager.IsValid());
	TestTrue(TEXT("EndPlay clears loaded data"), Builder->GetLoadedMapsData().IsEmpty());
	TestTrue(TEXT("EndPlay clears built data"), Builder->GetBuiltMapsData().IsEmpty());
	TestNull(TEXT("EndPlay releases map parameters"), Builder->GetMapGenerationParameters(PendingId));
	Entered.Broadcast();
	Complete.Broadcast();
	TestEqual(TEXT("Ended builder ignores entered notification"), Builder->EnteredCount, 0);
	TestEqual(TEXT("Ended builder ignores complete notification"), Builder->CompleteCount, 0);
	return true;
}

// Null results and stale build callbacks cannot complete or corrupt a retry.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapStaleBuildTest, "Limen.ProceduralGeneration.Maps.StaleBuildCallbacksAndNullResult",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapStaleBuildTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }
	const FGuid MapId = FGuid::NewGuid();
	ULimenProceduralMap* Map = FLimenProceduralMapTestAccess::SeedLoaded(Builder, MapId);
	Builder->bDeferBuild = true;
	int32 Finished = 0;
	Builder->GetOnMapFinishBuild().AddLambda([&](const FGuid&) { ++Finished; });
	Builder->BuildMap(MapId);
	if (!TestEqual(TEXT("First build pending"), Builder->BuildCallbacks.Num(), 1)) { return false; }
	TWeakObjectPtr<ALimenProceduralMapManager> FailedManager(Builder->GetMapManager(MapId));
	Builder->BuildCallbacks[0](true, nullptr);
	TestFalse(TEXT("Null build result is not built"), Builder->IsMapBuilt(MapId));
	TestFalse(TEXT("Null build result destroys manager"), FailedManager.IsValid());
	TestTrue(TEXT("Null build result preserves loaded data"), Builder->GetMapData(MapId) == Map);
	Builder->BuildMap(MapId);
	if (!TestEqual(TEXT("Retry pending"), Builder->BuildCallbacks.Num(), 2)) { return false; }
	ALimenProceduralMapManager* RetryManager = Builder->GetMapManager(MapId);
	Builder->BuildCallbacks[0](true, Map);
	Builder->BuildCallbacks[0](false, nullptr);
	TestFalse(TEXT("Stale callbacks cannot complete retry"), Builder->IsMapBuilt(MapId));
	TestTrue(TEXT("Stale failure preserves retry manager"), Builder->GetMapManager(MapId) == RetryManager);
	Builder->BuildCallbacks[1](true, Map);
	Builder->BuildCallbacks[1](true, Map);
	Builder->BuildCallbacks[1](false, nullptr);
	TestTrue(TEXT("Retry remains built"), Builder->IsMapBuilt(MapId));
	TestEqual(TEXT("Only one success event"), Finished, 1);
	TestEqual(TEXT("Only one completed build counted"), Builder->GetMapsBuilt(), 1);
	return true;
}

// Overlapping and stale destroy requests are rejected; a retry destroys exactly once.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapStaleDestroyTest, "Limen.ProceduralGeneration.Maps.StaleDestroyCallbacksAndRetry",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapStaleDestroyTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }
	const FGuid MapId = FGuid::NewGuid();
	ULimenProceduralMap* Map = FLimenProceduralMapTestAccess::SeedLoaded(Builder, MapId);
	Builder->BuildMap(MapId);
	Builder->bDeferDestroy = true;
	int32 Began = 0;
	int32 Finished = 0;
	Builder->GetOnMapBeginDestroy().AddLambda([&](const FGuid&) { ++Began; });
	Builder->GetOnMapFinishDestroy().AddLambda([&](const FGuid&) { ++Finished; });
	Builder->DestroyMap(MapId);
	Builder->DestroyMap(MapId);
	Builder->UnloadMap(MapId);
	TestEqual(TEXT("Overlapping destroy not dispatched"), Builder->DestroyRequestCount, 1);
	TestEqual(TEXT("Overlapping destroy emits no begin event"), Began, 1);
	TestTrue(TEXT("Cannot unload during destroy"), Builder->IsMapLoaded(MapId));
	if (!TestEqual(TEXT("First destroy pending"), Builder->DestroyCallbacks.Num(), 1)) { return false; }
	ALimenProceduralMapManager* Manager = Builder->GetMapManager(MapId);
	Builder->DestroyCallbacks[0](false, Map);
	TestTrue(TEXT("Failed destroy preserves built state"), Builder->IsMapBuilt(MapId));
	TestTrue(TEXT("Failed destroy preserves manager"), Builder->GetMapManager(MapId) == Manager);
	TestEqual(TEXT("Failed destroy emits no success"), Finished, 0);
	Builder->DestroyMap(MapId);
	if (!TestEqual(TEXT("Destroy retry pending"), Builder->DestroyCallbacks.Num(), 2)) { return false; }
	Builder->DestroyCallbacks[0](true, Map);
	TestTrue(TEXT("Old destroy cannot complete retry"), Builder->IsMapBuilt(MapId));
	Builder->DestroyCallbacks[1](true, Map);
	TestFalse(TEXT("Retry destroys map"), Builder->IsMapBuilt(MapId));
	TestEqual(TEXT("Retry emits one success"), Finished, 1);
	Builder->BuildMap(MapId);
	ALimenProceduralMapManager* Replacement = Builder->GetMapManager(MapId);
	Builder->DestroyCallbacks[1](true, Map);
	TestTrue(TEXT("Duplicate destroy cannot destroy rebuilt map"), Builder->IsMapBuilt(MapId));
	TestTrue(TEXT("Duplicate destroy preserves replacement"), Builder->GetMapManager(MapId) == Replacement);
	TestEqual(TEXT("Duplicate destroy emits no success"), Finished, 1);
	return true;
}

// Null, removed and duplicate generation results are rejected without resurrecting maps.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapNullGenerationTest, "Limen.ProceduralGeneration.Maps.NullAndStaleGenerationResults",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapNullGenerationTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }
	const FGuid MapId = FGuid::NewGuid();
	FLimenProceduralMapTestAccess::SeedLoading(Builder, MapId);
	int32 Finished = 0;
	Builder->GetOnMapFinishLoad().AddLambda([&](const FGuid&) { ++Finished; });
	FLimenProceduralMapTestAccess::FinishGeneration(Builder, true, MapId, nullptr);
	TestFalse(TEXT("Null generation result is not loaded"), Builder->IsMapLoaded(MapId));
	TestTrue(TEXT("Null generation result not enumerated"), Builder->GetLoadedMapsData().IsEmpty());
	ULimenProceduralMap* Map = NewObject<ULimenAutomationProceduralMap>(Builder);
	FLimenProceduralMapTestAccess::FinishGeneration(Builder, true, MapId, Map);
	TestFalse(TEXT("Removed generation cannot be resurrected"), Builder->IsMapLoaded(MapId));
	FLimenProceduralMapTestAccess::SeedLoaded(Builder, MapId);
	ULimenProceduralMap* LoadedMap = Builder->GetMapData(MapId);
	FLimenProceduralMapTestAccess::FinishGeneration(Builder, true, MapId, Map);
	TestTrue(TEXT("Duplicate success preserves loaded data"), Builder->GetMapData(MapId) == LoadedMap);
	Builder->UnloadMap(MapId);
	FLimenProceduralMapTestAccess::FinishGeneration(Builder, true, MapId, Map);
	TestFalse(TEXT("Unloaded map cannot be resurrected"), Builder->IsMapLoaded(MapId));
	TestEqual(TEXT("Rejected generation emits no success"), Finished, 0);
	return true;
}

// Pending build/destroy/generation callbacks arriving after EndPlay are ignored.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapEndedCallbacksTest, "Limen.ProceduralGeneration.Maps.EndPlayIgnoresPendingCallbacks",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapEndedCallbacksTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }
	const FGuid BuildId = FGuid::NewGuid();
	const FGuid DestroyId = FGuid::NewGuid();
	const FGuid LoadId = FGuid::NewGuid();
	ULimenProceduralMap* BuildMap = FLimenProceduralMapTestAccess::SeedLoaded(Builder, BuildId);
	ULimenProceduralMap* DestroyMap = FLimenProceduralMapTestAccess::SeedLoaded(Builder, DestroyId);
	FLimenProceduralMapTestAccess::SeedLoading(Builder, LoadId);
	Builder->BuildMap(DestroyId);
	Builder->bDeferBuild = true;
	Builder->bDeferDestroy = true;
	Builder->BuildMap(BuildId);
	Builder->DestroyMap(DestroyId);
	if (!TestEqual(TEXT("Build pending"), Builder->BuildCallbacks.Num(), 1) ||
		!TestEqual(TEXT("Destroy pending"), Builder->DestroyCallbacks.Num(), 1)) { return false; }
	int32 Finished = 0;
	Builder->GetOnMapFinishBuild().AddLambda([&](const FGuid&) { ++Finished; });
	Builder->GetOnMapFinishDestroy().AddLambda([&](const FGuid&) { ++Finished; });
	Builder->GetOnMapFinishLoad().AddLambda([&](const FGuid&) { ++Finished; });
	FLimenProceduralMapTestAccess::EndPlay(Builder);
	Builder->BuildCallbacks[0](true, BuildMap);
	Builder->BuildCallbacks[0](false, nullptr);
	Builder->DestroyCallbacks[0](true, DestroyMap);
	Builder->DestroyCallbacks[0](false, nullptr);
	FLimenProceduralMapTestAccess::FinishGeneration(Builder, true, LoadId, BuildMap);
	TestTrue(TEXT("Ended builder remains empty"), Builder->GetLoadedMapsData().IsEmpty());
	TestTrue(TEXT("Ended builder has no built maps"), Builder->GetBuiltMapsData().IsEmpty());
	TestEqual(TEXT("Late callbacks emit no success"), Finished, 0);
	TestEqual(TEXT("Late callbacks do not increment build count"), Builder->GetMapsBuilt(), 1);
	return true;
}

// Invalid state transitions (build unloaded maps, unload built maps, etc.) are rejected.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapInvalidTransitionsTest, "Limen.ProceduralGeneration.Maps.RejectsInvalidTransitions",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapInvalidTransitionsTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }
	const FGuid MapId = FGuid::NewGuid();
	Builder->BuildMap(MapId);
	Builder->DestroyMap(MapId);
	Builder->UnloadMap(MapId);
	TestFalse(TEXT("Unknown collection returns invalid map id"), Builder->LoadMap(TEXT("Missing"), 0).IsValid());
	TestEqual(TEXT("Unknown map cannot begin build"), Builder->BuildRequestCount, 0);
	TestEqual(TEXT("Unknown map cannot begin destroy"), Builder->DestroyRequestCount, 0);
	ULimenProceduralMap* Map = FLimenProceduralMapTestAccess::SeedLoaded(Builder, MapId);
	Builder->DestroyMap(MapId);
	TestEqual(TEXT("Unbuilt map cannot begin destroy"), Builder->DestroyRequestCount, 0);
	Builder->bDeferBuild = true;
	Builder->BuildMap(MapId);
	Builder->UnloadMap(MapId);
	TestTrue(TEXT("Cannot unload during build"), Builder->IsMapLoaded(MapId));
	if (!TestEqual(TEXT("One pending build"), Builder->BuildCallbacks.Num(), 1)) { return false; }
	Builder->BuildCallbacks[0](true, Map);
	Builder->BuildMap(MapId);
	Builder->UnloadMap(MapId);
	TestEqual(TEXT("Built map cannot build again"), Builder->BuildRequestCount, 1);
	TestTrue(TEXT("Built map cannot unload before destroy"), Builder->IsMapBuilt(MapId));
	Builder->DestroyMap(MapId);
	Builder->UnloadMap(MapId);
	TestFalse(TEXT("Valid destroy then unload succeeds"), Builder->IsMapLoaded(MapId));
	return true;
}

// A failure detected before LoadMap returns is reported and yields an invalid id.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapSyncLoadFailureTest, "Limen.ProceduralGeneration.Maps.SynchronousLoadFailureIsReported",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapSyncLoadFailureTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }
	FProceduralMapGroup Group;
	Group.GroupName = TEXT("Broken");
	Group.GroupMaps.SetNum(1);
	Builder->AddMapCollection(Group);
	FGuid BeganId;
	FGuid FailedId;
	int32 Failed = 0;
	int32 Finished = 0;
	Builder->GetOnMapBeginLoad().AddLambda([&](const FGuid& Id) { BeganId = Id; });
	Builder->GetOnMapLoadFailed().AddLambda([&](const FGuid& Id) { ++Failed; FailedId = Id; });
	Builder->GetOnMapFinishLoad().AddLambda([&](const FGuid&) { ++Finished; });
	TestFalse(TEXT("Failed load returns an invalid id"), Builder->LoadMap(TEXT("Broken"), 0).IsValid());
	TestEqual(TEXT("Failure is reported once"), Failed, 1);
	TestTrue(TEXT("Failure names the instance that began loading"), FailedId.IsValid() && FailedId == BeganId);
	TestEqual(TEXT("Failure emits no success"), Finished, 0);
	return true;
}

// A failure reported by the algorithm arrives on a later tick, after LoadMap has returned the id.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapAsyncLoadFailureTest, "Limen.ProceduralGeneration.Maps.AsynchronousLoadFailureIsReported",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapAsyncLoadFailureTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }
	TStrongObjectPtr<ULimenAutomationMapParameters> Settings{NewObject<ULimenAutomationMapParameters>()};
	Settings->AlgorithmClass = ULimenFailingMapAlgorithm::StaticClass();
	FProceduralMapGroup Group;
	Group.GroupName = TEXT("Broken");
	Group.GroupMaps.Add(TSoftObjectPtr<UProceduralMapParameters>(Settings.Get()));
	Builder->AddMapCollection(Group);
	FGuid FailedId;
	int32 Failed = 0;
	Builder->GetOnMapLoadFailed().AddLambda([&](const FGuid& Id) { ++Failed; FailedId = Id; });
	const FGuid MapId = Builder->LoadMap(TEXT("Broken"), 0);
	TestTrue(TEXT("Pending failure still returns the id"), MapId.IsValid());
	TestEqual(TEXT("Failure is not reported before LoadMap returns"), Failed, 0);
	FTSTicker::GetCoreTicker().Tick(0.f);
	TestEqual(TEXT("Failure is reported once"), Failed, 1);
	TestTrue(TEXT("Failure carries the returned id"), FailedId == MapId);
	TestNull(TEXT("Failed instance is removed"), Builder->GetMapAlgorithm(MapId));
	return true;
}

// Listeners re-entering the builder while a map unloads are rejected.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapReentrantUnloadTest, "Limen.ProceduralGeneration.Maps.RejectsReentrancyDuringUnload",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapReentrantUnloadTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }
	const FGuid MapId = FGuid::NewGuid();
	FLimenProceduralMapTestAccess::SeedLoaded(Builder, MapId);
	int32 Began = 0;
	int32 Finished = 0;
	Builder->GetOnMapBeginUnload().AddLambda([&](const FGuid& Id)
	{
		if (++Began > 1) { return; }
		Builder->UnloadMap(Id);
		Builder->BuildMap(Id);
	});
	Builder->GetOnMapFinishUnload().AddLambda([&](const FGuid&) { ++Finished; });
	Builder->UnloadMap(MapId);
	TestEqual(TEXT("One begin unload notification"), Began, 1);
	TestEqual(TEXT("One finish unload notification"), Finished, 1);
	TestEqual(TEXT("Build is not dispatched during unload"), Builder->BuildRequestCount, 0);
	TestFalse(TEXT("Map is unloaded"), Builder->IsMapLoaded(MapId));
	return true;
}

// With duplicate group names only the first group is consulted, matching how maps are loaded.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenProceduralMapDuplicateGroupTest, "Limen.ProceduralGeneration.Maps.DuplicateGroupNamesUseFirstGroup",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenProceduralMapDuplicateGroupTest::RunTest(const FString& Parameters)
{
	FLimenProceduralTestWorld Fixture;
	if (!TestNotNull(TEXT("Transient world"), Fixture.World)) { return false; }
	ALimenAutomationMapBuilder* Builder = Fixture.World->SpawnActor<ALimenAutomationMapBuilder>();
	if (!TestNotNull(TEXT("Builder"), Builder)) { return false; }
	FProceduralMapGroup Short;
	Short.GroupName = TEXT("Rooms");
	Short.GroupMaps.SetNum(1);
	Builder->AddMapCollection(Short);
	FProceduralMapGroup Long;
	Long.GroupName = TEXT("Rooms");
	Long.GroupMaps.SetNum(3);
	Builder->AddMapCollection(Long);
	TestTrue(TEXT("Index within the first group exists"), Builder->DoesMapExist(TEXT("Rooms"), 0));
	TestFalse(TEXT("Index only in a later group does not exist"), Builder->DoesMapExist(TEXT("Rooms"), 2));
	TestFalse(TEXT("Index only in a later group cannot load"), Builder->LoadMap(TEXT("Rooms"), 2).IsValid());
	return true;
}

#endif