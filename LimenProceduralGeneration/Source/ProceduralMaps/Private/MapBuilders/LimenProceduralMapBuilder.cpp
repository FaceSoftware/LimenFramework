// Copyright Face Software. All Rights Reserved.


// Implementation of ALimenProceduralMapBuilder: the map lifecycle (load/build/destroy/unload).
// Each build and destroy operation carries its own FGuid so stale asynchronous callbacks can be
// detected and discarded when the instance state has moved on.

#include "MapBuilders/LimenProceduralMapBuilder.h"

#include "DataAssets/ProceduralMapParameters.h"
#include "Engine/World.h"
#include "MapBuildAlgorithms/LimenMapAlgorithm.h"
#include "Maps/LimenProceduralMap.h"
#include "Misc/DataValidation.h"


/** @brief Initializes lifecycle defaults and binds the asynchronous generation callback. */
ALimenProceduralMapBuilder::ALimenProceduralMapBuilder(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	PrimaryActorTick.bTickEvenWhenPaused = false;
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	MapsBuilt = 0;
	
	AlgorithmFinishDelegate.BindUObject(this, &ThisClass::AlgorithmFinish);
}

/** @brief Forwards actor registry notifications to the gameplay manager base. */
void ALimenProceduralMapBuilder::NotifyActorRegistry(const FGameplayTag& Id, AActor* Actor)
{
	Super::NotifyActorRegistry(Id, Actor);

	// Todo: Feed data to map managers
}

/** @brief Registers a copy of a map collection. */
void ALimenProceduralMapBuilder::AddMapCollection(const FProceduralMapGroup& Collection)
{
	MapCollections.Add(Collection);
}

/** @brief Registers a map collection, moving its contents when possible. */
void ALimenProceduralMapBuilder::AddMapCollection(FProceduralMapGroup&& Collection)
{
	MapCollections.Add(MoveTempIfPossible(Collection));
}

/** @brief Removes all registered map collections. */
void ALimenProceduralMapBuilder::ClearMapCollection()
{
	MapCollections.Empty(0);
}

/** @brief Creates a map instance and starts asynchronous loading and generation. */
FGuid ALimenProceduralMapBuilder::LoadMap(const FName GroupName, const int32 Index)
{
	if (bEndingPlay || !DoesMapExist(GroupName, Index)) { return FGuid(); }

	const FGuid MapId = FGuid::NewGuid();

	MapInstances.Add(MapId, FMapInstance(GroupName, Index));
	
	MapBeingLoad(MapId);
	GetOnMapBeginLoad().Broadcast(MapId);
	
	LoadMap_Internal(MapId);
	return MapInstances.Contains(MapId) ? MapId : FGuid();
}

/** @brief Begins building world content for a loaded map when no lifecycle operation is active. */
void ALimenProceduralMapBuilder::BuildMap(const FGuid& MapId)
{
	FMapInstance* Instance = MapInstances.Find(MapId);
	if (bEndingPlay || !Instance || !Instance->bIsLoaded || Instance->bIsBuilt || Instance->bIsUnloading ||
		Instance->BuildOperation.IsValid() || Instance->DestroyOperation.IsValid()) { return; }
	Instance->BuildOperation = FGuid::NewGuid();
	
	MapBeginBuild(MapId, GetMapData(MapId));
	if (bEndingPlay || !GetMapManager(MapId))
	{
		if (FMapInstance* Current = MapInstances.Find(MapId)) { Current->BuildOperation.Invalidate(); }
		return;
	}
	GetOnMapBeginBuild().Broadcast(MapId);
	
	BuildMap_Internal(MapId);
}

/** @brief Begins destroying built world content while retaining generated map data. */
void ALimenProceduralMapBuilder::DestroyMap(const FGuid& MapId)
{
	FMapInstance* Instance = MapInstances.Find(MapId);
	if (bEndingPlay || !Instance || !Instance->bIsBuilt || Instance->bIsUnloading ||
		Instance->BuildOperation.IsValid() || Instance->DestroyOperation.IsValid()) { return; }
	Instance->DestroyOperation = FGuid::NewGuid();

	MapBeginDestroy(MapId, GetMapData(MapId));
	GetOnMapBeginDestroy().Broadcast(MapId);
	
	DestroyMap_Internal(MapId);
}

/** @brief Removes a loaded map instance when it is neither built nor busy. */
void ALimenProceduralMapBuilder::UnloadMap(const FGuid& MapId)
{
	FMapInstance* Instance = MapInstances.Find(MapId);
	if (bEndingPlay || !Instance || !Instance->bIsLoaded || Instance->bIsBuilt || Instance->bIsUnloading ||
		Instance->BuildOperation.IsValid() || Instance->DestroyOperation.IsValid()) { return; }
	Instance->bIsUnloading = true;
	
	MapBeginUnload(MapId);
	GetOnMapBeginUnload().Broadcast(MapId);
	
	UnloadMap_Internal(MapId);
}

/** @brief Checks whether the identified map has generated data available. */
bool ALimenProceduralMapBuilder::IsMapLoaded(const FGuid& MapId) const
{
	const FMapInstance* Instance = MapInstances.Find(MapId);
	if (!Instance) { return false; }
	
	return Instance->bIsLoaded;
}

/** @brief Checks whether world content has been built for the identified map. */
bool ALimenProceduralMapBuilder::IsMapBuilt(const FGuid& MapId) const
{
	const FMapInstance* Instance = MapInstances.Find(MapId);
	if (!Instance) { return false; }
	
	return Instance->bIsBuilt;
}

/** @brief Checks whether the named collection contains the requested index. */
bool ALimenProceduralMapBuilder::DoesMapExist(const FName GroupName, const int32 Index) const
{
	const FProceduralMapGroup* Group = MapCollections.FindByKey(GroupName);
	return Group && Group->GroupMaps.IsValidIndex(Index);
}

/** @brief Returns the number of entries in a collection, or zero when absent. */
int32 ALimenProceduralMapBuilder::GetCollectionMapCount(const FName& CollectionName) const
{
	const FProceduralMapGroup* TargetGroup = MapCollections.FindByPredicate([&CollectionName](const FProceduralMapGroup& Group)
	{
		return Group.GroupName == CollectionName;
	});
	
	return TargetGroup ? TargetGroup->GroupMaps.Num() : 0;
}

/** @brief Collects weak references to the generated data of loaded maps. */
TArray<TWeakObjectPtr<ULimenProceduralMap>> ALimenProceduralMapBuilder::GetLoadedMapsData() const
{
	TArray<TWeakObjectPtr<ULimenProceduralMap>> Out;
	for (const auto& Map : MapInstances)
	{
		if (Map.Value.bIsLoaded)
		{
			Out.Add(TWeakObjectPtr(Map.Value.MapData.Get()));
		}
	}
	return Out;
}

/** @brief Collects weak references to the generated data of built maps. */
TArray<TWeakObjectPtr<ULimenProceduralMap>> ALimenProceduralMapBuilder::GetBuiltMapsData() const
{
	TArray<TWeakObjectPtr<ULimenProceduralMap>> Out;
	for (const auto& Map : MapInstances)
	{
		if (Map.Value.bIsBuilt)
		{
			Out.Add(TWeakObjectPtr(Map.Value.MapData.Get()));
		}
	}
	return Out;
}

/** @brief Returns the cumulative number of successfully built maps. */
int32 ALimenProceduralMapBuilder::GetMapsBuilt() const
{
	return MapsBuilt;
}

/** @brief Returns the delegate broadcast when building begins. */
ALimenProceduralMapBuilder::FOnMapUpdate& ALimenProceduralMapBuilder::GetOnMapBeginBuild()
{
	return OnMapBeginBuild;
}

/** @brief Returns the delegate broadcast when building finishes. */
ALimenProceduralMapBuilder::FOnMapUpdate& ALimenProceduralMapBuilder::GetOnMapFinishBuild()
{
	return OnMapFinishBuild;
}

/** @brief Returns the delegate broadcast when loading begins. */
ALimenProceduralMapBuilder::FOnMapUpdate& ALimenProceduralMapBuilder::GetOnMapBeginLoad()
{
	return OnMapBeginLoad;
}

/** @brief Returns the delegate broadcast when loading finishes. */
ALimenProceduralMapBuilder::FOnMapUpdate& ALimenProceduralMapBuilder::GetOnMapFinishLoad()
{
	return OnMapFinishLoad;
}

/** @brief Returns the delegate broadcast when loading fails. */
ALimenProceduralMapBuilder::FOnMapUpdate& ALimenProceduralMapBuilder::GetOnMapLoadFailed()
{
	return OnMapLoadFailed;
}

/** @brief Returns the delegate broadcast when unloading begins. */
ALimenProceduralMapBuilder::FOnMapUpdate& ALimenProceduralMapBuilder::GetOnMapBeginUnload()
{
	return OnMapBeginUnload;
}

/** @brief Returns the delegate broadcast when unloading finishes. */
ALimenProceduralMapBuilder::FOnMapUpdate& ALimenProceduralMapBuilder::GetOnMapFinishUnload()
{
	return OnMapFinishUnload;
}

/** @brief Returns the delegate broadcast when destruction begins. */
ALimenProceduralMapBuilder::FOnMapUpdate& ALimenProceduralMapBuilder::GetOnMapBeginDestroy()
{
	return OnMapBeginDestroy;
}

/** @brief Returns the delegate broadcast when destruction finishes. */
ALimenProceduralMapBuilder::FOnMapUpdate& ALimenProceduralMapBuilder::GetOnMapFinishDestroy()
{
	return OnMapFinishDestroy;
}

/** @brief Restores the state retired by EndPlay and validates configured map assets in editor builds. */
void ALimenProceduralMapBuilder::BeginPlay()
{
	// The actor can begin play again, e.g. after its streaming level is hidden and shown.
	bEndingPlay = false;
	AlgorithmFinishDelegate.BindUObject(this, &ThisClass::AlgorithmFinish);
	
	Super::BeginPlay();

#if WITH_EDITOR

	for (const FProceduralMapGroup& Collection : MapCollections)
	{
		for (auto& Map : Collection.GroupMaps)
		{
			ensureMsgf(!Map.IsNull(), TEXT("Map builder contains an invalid data asset"));
		}
	}

#endif
}

/** @brief Cancels generation and retires map managers and instances before ending play. */
void ALimenProceduralMapBuilder::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bEndingPlay = true;
	AlgorithmFinishDelegate.Unbind();
	TMap<FGuid, FMapInstance> RetiredInstances = MoveTemp(MapInstances);
	MapInstances.Empty();
	for (auto& Map : RetiredInstances)
	{
		if (Map.Value.MapAlgorithm.IsValid()) { Map.Value.MapAlgorithm->CancelGeneration(); }
		if (Map.Value.MapManager.IsValid()) { Map.Value.MapManager->Destroy(); }
	}

	Super::EndPlay(EndPlayReason);
}

/** @brief Verifies that a map is not loaded when its load transition starts. */
void ALimenProceduralMapBuilder::MapBeingLoad(const FGuid& MapId)
{
	check(!IsMapLoaded(MapId));
}

/** @brief Stores generated map data and marks the instance loaded. */
void ALimenProceduralMapBuilder::MapFinishLoad(const FGuid& MapId, ULimenProceduralMap* Map)
{
	check(!IsMapLoaded(MapId));
	FMapInstance& Instance = MapInstances.FindChecked(MapId);
	Instance.MapData = TStrongObjectPtr(Map);
	Instance.bIsLoaded = true;
}

/** @brief Creates the map manager actor before world content is built. */
void ALimenProceduralMapBuilder::MapBeginBuild(const FGuid& MapId, ULimenProceduralMap* Map)
{
	check(!IsMapBuilt(MapId))
	
	UClass* ManagerClass = MapInstances.FindChecked(MapId).MapParameters->GetManagerClass();
	
	ALimenProceduralMapManager* Manager = nullptr;
	if (ManagerClass)
	{
		Manager = GetWorld()->SpawnActor<ALimenProceduralMapManager>(ManagerClass);
		
		// Spawning can run the manager's BeginPlay, which may reallocate or empty MapInstances.
		FMapInstance* Instance = MapInstances.Find(MapId);
		if (bEndingPlay || !Instance)
		{
			if (Manager) { Manager->Destroy(); }
			return;
		}
		Instance->MapManager = TStrongObjectPtr(Manager);
	}
	
	MapManagerCreated(MapId, Manager);
}

/** @brief Marks the map built, binds manager notifications and notifies the manager. */
void ALimenProceduralMapBuilder::MapFinishBuild(const FGuid& MapId, ULimenProceduralMap* Map)
{
	check(!IsMapBuilt(MapId))
	
	ALimenProceduralMapManager* MapManager = GetMapManager(MapId);
	check(MapManager)
	
	if (LIKELY(MapManager))
	{
		TWeakObjectPtr WeakThis(this);
		TWeakObjectPtr WeakManager(MapManager);
		MapManager->GetMapEnteredDelegate().AddLambda([WeakThis, WeakManager, MapId]
		{
			if (WeakThis.IsValid() && !WeakThis->bEndingPlay && WeakManager.IsValid() &&
				WeakThis->IsMapBuilt(MapId) && WeakThis->GetMapManager(MapId) == WeakManager.Get())
			{
				WeakThis->MapEntered(MapId);
			}
		});
		MapManager->GetMapCompleteDelegate().AddLambda([WeakThis, WeakManager, MapId]
		{
			if (WeakThis.IsValid() && !WeakThis->bEndingPlay && WeakManager.IsValid() &&
				WeakThis->IsMapBuilt(MapId) && WeakThis->GetMapManager(MapId) == WeakManager.Get())
			{
				WeakThis->MapComplete(MapId);
			}
		});
	}
	
	MapsBuilt++;

	FMapInstance& InstanceRef = MapInstances.FindChecked(MapId);
	InstanceRef.bIsBuilt = true;
	if (MapManager) { MapManager->MapBuilt(Map); }
}

/** @brief Verifies that the map is built when its destruction transition starts. */
void ALimenProceduralMapBuilder::MapBeginDestroy(const FGuid& MapId, ULimenProceduralMap* Map)
{
	check(IsMapBuilt(MapId))
}

/** @brief Clears the built state and destroys the associated manager actor. */
void ALimenProceduralMapBuilder::MapFinishDestroy(const FGuid& MapId, ULimenProceduralMap* Map)
{
	check(IsMapBuilt(MapId))
	
	FMapInstance& Instance = MapInstances.FindChecked(MapId);
	Instance.bIsBuilt = false;

	TStrongObjectPtr<ALimenProceduralMapManager> RetiredManager = MoveTemp(Instance.MapManager);
	if (RetiredManager.IsValid()) { RetiredManager->Destroy(); }
}

/** @brief Verifies that the map is loaded when unloading begins. */
void ALimenProceduralMapBuilder::MapBeginUnload(const FGuid& MapId)
{
	check(IsMapLoaded(MapId));
}

/** @brief Verifies that the map is no longer loaded after unloading. */
void ALimenProceduralMapBuilder::MapFinishUnload(const FGuid& MapId)
{
	check(!IsMapLoaded(MapId));
}

/** @brief Extension hook called after a map manager has been created. */
void ALimenProceduralMapBuilder::MapManagerCreated(const FGuid& MapId, ALimenProceduralMapManager* MapManager)
{
}

/** @brief Extension hook called when the map manager reports entry. */
void ALimenProceduralMapBuilder::MapEntered(const FGuid& MapId)
{
}

/** @brief Extension hook called when the map manager reports completion. */
void ALimenProceduralMapBuilder::MapComplete(const FGuid& MapId)
{
}

/** @brief Resolves map settings, creates its algorithm and starts generation. */
void ALimenProceduralMapBuilder::LoadMap_Internal(const FGuid& MapId)
{
	FMapInstance& Instance = MapInstances.FindChecked(MapId);
	const FName MapGroupName = Instance.MapGroup;
	const int32 MapIndex = Instance.MapIndex;
	
	FProceduralMapGroup* Group = MapCollections.FindByKey(MapGroupName);
	check(Group)
	
	UProceduralMapParameters* Parameters = Group->GroupMaps[MapIndex].LoadSynchronous();
	if (!IsValid(Parameters))
	{
		AlgorithmFinish(false, MapId, nullptr);
		return;
	}
#if WITH_EDITOR
	FDataValidationContext Context;
	if (Parameters->IsDataValid(Context) == EDataValidationResult::Invalid)
	{
		AlgorithmFinish(false, MapId, nullptr);
		return;
	}
#endif

	const TSubclassOf<ULimenMapAlgorithm> AlgorithmClass = Parameters->GetGenerationAlgorithm();
	if (!AlgorithmClass || AlgorithmClass == ULimenMapAlgorithm::StaticClass() ||
		AlgorithmClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists))
	{
		AlgorithmFinish(false, MapId, nullptr);
		return;
	}
	
	ULimenMapAlgorithm* Algorithm = NewObject<ULimenMapAlgorithm>(this, AlgorithmClass);
	check(Algorithm)

	Instance.MapParameters = TStrongObjectPtr(Parameters);
	Instance.MapAlgorithm = TStrongObjectPtr(Algorithm);
	
	Algorithm->CreateMap(MapId, Parameters, AlgorithmFinishDelegate);
}

/** @brief Dispatches a build request and accepts only its matching completion callback. */
void ALimenProceduralMapBuilder::BuildMap_Internal(const FGuid& MapId)
{
	const FMapInstance* Instance = MapInstances.Find(MapId);
	if (bEndingPlay || !Instance || !Instance->BuildOperation.IsValid()) { return; }
	const FGuid Operation = Instance->BuildOperation;
	TWeakObjectPtr WeakThis = this;
	StartBuildingMap(MapId, [WeakThis, MapId, Operation] (const bool bSuccess,
										   ULimenProceduralMap* Map)
	{
		if (!WeakThis.IsValid() || WeakThis->bEndingPlay) { return; }
		FMapInstance* Current = WeakThis->MapInstances.Find(MapId);
		if (!Current || Current->BuildOperation != Operation || Current->bIsBuilt) { return; }
		if (!bSuccess || !IsValid(Map))
		{
			Current->BuildOperation.Invalidate();
			TStrongObjectPtr<ALimenProceduralMapManager> FailedManager = MoveTemp(Current->MapManager);
			if (FailedManager.IsValid()) { FailedManager->Destroy(); }
			return;
		}
		
		WeakThis->MapFinishBuild(MapId, Map);
		if (!WeakThis.IsValid()) { return; }
		Current = WeakThis->MapInstances.Find(MapId);
		if (WeakThis->bEndingPlay || !Current || Current->BuildOperation != Operation) { return; }
		Current->BuildOperation.Invalidate();
		WeakThis->GetOnMapFinishBuild().Broadcast(MapId);
	});
}

/** @brief Dispatches a destroy request and accepts only its matching completion callback. */
void ALimenProceduralMapBuilder::DestroyMap_Internal(const FGuid& MapId)
{
	const FMapInstance* Instance = MapInstances.Find(MapId);
	if (bEndingPlay || !Instance || !Instance->DestroyOperation.IsValid()) { return; }
	const FGuid Operation = Instance->DestroyOperation;

	TWeakObjectPtr WeakThis = this;
	StartDestroyingMap(MapId, [WeakThis, MapId, Operation] (const bool bSuccess,
										   ULimenProceduralMap* Map)
	{
		if (!WeakThis.IsValid() || WeakThis->bEndingPlay) { return; }
		FMapInstance* Current = WeakThis->MapInstances.Find(MapId);
		if (!Current || Current->DestroyOperation != Operation || !Current->bIsBuilt) { return; }
		if (!bSuccess)
		{
			Current->DestroyOperation.Invalidate();
			return;
		}

		WeakThis->MapFinishDestroy(MapId, Map);
		if (!WeakThis.IsValid()) { return; }
		Current = WeakThis->MapInstances.Find(MapId);
		if (WeakThis->bEndingPlay || !Current || Current->DestroyOperation != Operation) { return; }
		Current->DestroyOperation.Invalidate();
		WeakThis->GetOnMapFinishDestroy().Broadcast(MapId);
	});
}

/** @brief Removes the instance and broadcasts completion of unloading. */
void ALimenProceduralMapBuilder::UnloadMap_Internal(const FGuid& MapId)
{
	MapInstances.Remove(MapId);
	
	MapFinishUnload(MapId);
	GetOnMapFinishUnload().Broadcast(MapId);
}

/** @brief Handles generation results: ignores stale requests, removes failed ones and reports their failure. */
void ALimenProceduralMapBuilder::AlgorithmFinish(const bool bSuccess, const FGuid& MapId, ULimenProceduralMap* Map)
{
	const FMapInstance* Instance = MapInstances.Find(MapId);
	if (bEndingPlay || !Instance || Instance->bIsLoaded) { return; }
	if (!bSuccess || !IsValid(Map))
	{
		MapInstances.Remove(MapId);
		GetOnMapLoadFailed().Broadcast(MapId);
		return;
	}
		
	MapFinishLoad(MapId, Map);
	if (!bEndingPlay && IsMapLoaded(MapId)) { GetOnMapFinishLoad().Broadcast(MapId); }
}
