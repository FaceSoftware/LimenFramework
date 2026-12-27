// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenGameplayManager.h"
#include "MapBuildAlgorithms/LimenMapAlgorithm.h"
#include "Managers/LimenProceduralMapManager.h"
#include "Maps/LimenProceduralMap.h"
#include "DataAssets/ProceduralMapParameters.h"
#include "LimenProceduralMapBuilder.generated.h"


/**
 * @brief A named collection of procedural map parameter assets.
 */
USTRUCT(BlueprintType)
struct FProceduralMapGroup
{
	GENERATED_BODY()

	/** @brief Name identifying this group; used to look it up when loading maps. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Maps")
	FName GroupName;

	/** @brief Parameter assets available in this group, addressed by index. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Maps")
	TArray<TSoftObjectPtr<UProceduralMapParameters>> GroupMaps;
	
	/** @brief Allows comparing the group name directly against a raw FName. */
	bool operator==(const FName& InGroupName) const
	{
		return GroupName == InGroupName;
	}
};


/**
 * @brief Abstract gameplay manager owning the procedural map lifecycle.
 * Loads map parameters from collections, generates maps on worker threads via
 * ULimenMapAlgorithm, builds and destroys world content through the StartBuildingMap
 * and StartDestroyingMap overrides, and tracks per-map state identified by FGuid.
 */
UCLASS(Abstract, NotBlueprintable)
class PROCEDURALMAPS_API ALimenProceduralMapBuilder : public ALimenGameplayManager
{
	GENERATED_BODY()
	
public:
	/** @brief Broadcast with the id of a map whose lifecycle stage changed. */
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnMapUpdate, const FGuid& Map);
	
	/** @brief Initializes default tick/replication settings and binds the algorithm completion callback. */
	explicit ALimenProceduralMapBuilder(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	/** @brief Chains to Super; actor registry data is not yet forwarded to map managers. */
	virtual void NotifyActorRegistry(const FGameplayTag& Id, AActor* Actor) override;
	
	/** @brief Adds a copy of the given map collection. */
	void AddMapCollection(const FProceduralMapGroup& Collection);
	/** @brief Adds the given map collection, moving its contents when possible. */
	void AddMapCollection(FProceduralMapGroup&& Collection);
	/** @brief Removes all registered map collections. */
	void ClearMapCollection();

	/**
	 * @brief Starts loading the map at Index within GroupName.
	 * @param GroupName Name of the collection containing the map.
	 * @param Index Index of the map inside the collection.
	 * @return New map id, or an invalid guid if the map does not exist, play has ended or loading
	 * failed before this call returned.
	 * @note The GetOnMapLoadFailed delegate can fire before this call returns, with the id of the
	 * discarded instance. Failures reported by the generation algorithm arrive on a later tick.
	 */
	FGuid LoadMap(const FName GroupName, const int32 Index);
	/** @brief Builds world content for a loaded map; ignored while another build/destroy operation is in flight. */
	void BuildMap(const FGuid& MapId);
	/** @brief Destroys the built world content of a map, keeping its generated data loaded. */
	void DestroyMap(const FGuid& MapId);
	/** @brief Removes a loaded (but not built) map instance and releases its data. */
	void UnloadMap(const FGuid& MapId);

	/** @return True if the map's parameters have been generated and its data is available. */
	bool IsMapLoaded(const FGuid& MapId) const;
	/** @return True if the map's world content is currently built. */
	bool IsMapBuilt(const FGuid& MapId) const;
	/** @return True if GroupName contains a valid map at Index. */
	bool DoesMapExist(const FName GroupName, const int32 Index) const;

	/** @return Number of maps in the named collection, or 0 if the collection is unknown. */
	int32 GetCollectionMapCount(const FName& CollectionName) const;

	/**
	 * @brief Returns the map manager associated with a map id.
	 * @tparam T Manager class, derived from ALimenProceduralMapManager.
	 * @param MapId Id of the map to query.
	 * @return The manager cast to T, or nullptr if unavailable.
	 */
	template<typename T = ALimenProceduralMapManager>
	FORCEINLINE T* GetMapManager(const FGuid& MapId) const
	{
		static_assert(TIsDerivedFrom<T, ALimenProceduralMapManager>::Value);
		
		const FMapInstance* Instance = MapInstances.Find(MapId);
		if (!Instance) { return nullptr; }
		return Cast<T>(Instance->MapManager.Get());
	}
	
	/**
	 * @brief Returns the generation algorithm associated with a map id.
	 * @tparam T Algorithm class, derived from ULimenMapAlgorithm.
	 * @param MapId Id of the map to query.
	 * @return The algorithm cast to T, or nullptr if unavailable.
	 */
	template<typename T = ULimenMapAlgorithm>
	FORCEINLINE T* GetMapAlgorithm(const FGuid& MapId) const
	{
		static_assert(TIsDerivedFrom<T, ULimenMapAlgorithm>::Value);
		
		const FMapInstance* Instance = MapInstances.Find(MapId);
		if (!Instance) { return nullptr; }
		return Cast<T>(Instance->MapAlgorithm.Get());
	}

	/**
	 * @brief Returns the generation parameters associated with a map id.
	 * @tparam T Parameters class, derived from UProceduralMapParameters.
	 * @param MapId Id of the map to query.
	 * @return The parameters cast to T, or nullptr if unavailable.
	 */
	template<typename T = UProceduralMapParameters>
	FORCEINLINE T* GetMapGenerationParameters(const FGuid& MapId) const
	{
		static_assert(TIsDerivedFrom<T, UProceduralMapParameters>::Value);
		
		const FMapInstance* Instance = MapInstances.Find(MapId);
		if (!Instance) { return nullptr; }
		return Cast<T>(Instance->MapParameters.Get());
	}

	/**
	 * @brief Returns the generated map data associated with a map id.
	 * @tparam T Map class, derived from ULimenProceduralMap.
	 * @param MapId Id of the map to query.
	 * @return The map data cast to T, or nullptr if unavailable.
	 */
	template<typename T = ULimenProceduralMap>
	FORCEINLINE T* GetMapData(const FGuid& MapId) const
	{
		static_assert(TIsDerivedFrom<T, ULimenProceduralMap>::Value);
		
		const FMapInstance* Instance = MapInstances.Find(MapId);
		if (!Instance) { return nullptr; }
		return Cast<T>(Instance->MapData.Get());
	}

	/** @return Weak pointers to all currently loaded maps. */
	TArray<TWeakObjectPtr<ULimenProceduralMap>> GetLoadedMapsData() const;
	/** @return Weak pointers to all currently built maps. */
	TArray<TWeakObjectPtr<ULimenProceduralMap>> GetBuiltMapsData() const;

	/** @return Total number of maps successfully built since the builder started (cumulative). */
	int32 GetMapsBuilt() const;

	/** @return Delegate broadcast when a map begins building. */
	FOnMapUpdate& GetOnMapBeginBuild();
	/** @return Delegate broadcast when a map finishes building. */
	FOnMapUpdate& GetOnMapFinishBuild();
	/** @return Delegate broadcast when a map begins loading. */
	FOnMapUpdate& GetOnMapBeginLoad();
	/** @return Delegate broadcast when a map finishes loading. */
	FOnMapUpdate& GetOnMapFinishLoad();
	/**
	 * @return Delegate broadcast when a map fails to load, after its instance has been removed.
	 * Can fire before LoadMap returns.
	 */
	FOnMapUpdate& GetOnMapLoadFailed();
	/** @return Delegate broadcast when a map begins unloading. */
	FOnMapUpdate& GetOnMapBeginUnload();
	/** @return Delegate broadcast when a map finishes unloading. */
	FOnMapUpdate& GetOnMapFinishUnload();
	/** @return Delegate broadcast when a map begins being destroyed. */
	FOnMapUpdate& GetOnMapBeginDestroy();
	/** @return Delegate broadcast when a map finishes being destroyed. */
	FOnMapUpdate& GetOnMapFinishDestroy();

protected:
	/** @brief Callback invoked when an asynchronous build or destroy operation completes. */
	typedef TFunction<void(bool, ULimenProceduralMap*)> FMapBuildCallback;
	
	/** @brief Configured collections of map parameter assets. */
	UPROPERTY(EditDefaultsOnly, Category="Map Builder")
	TArray<FProceduralMapGroup> MapCollections;
	
	/** @brief Validates that all configured map assets resolve (editor builds only). */
	virtual void BeginPlay() override;
	/** @brief Cancels in-flight generation, destroys managers and retires all map instances. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** @brief Called when a map load begins; asserts the map is not already loaded. */
	virtual void MapBeingLoad(const FGuid& MapId);
	/** @brief Stores the generated map data and marks the instance as loaded. */
	virtual void MapFinishLoad(const FGuid& MapId, ULimenProceduralMap* Map);
	/** @brief Spawns the map manager actor for the instance before building starts. */
	virtual void MapBeginBuild(const FGuid& MapId, ULimenProceduralMap* Map);
	/** @brief Marks the instance built, wires manager notifications and notifies the manager. */
	virtual void MapFinishBuild(const FGuid& MapId, ULimenProceduralMap* Map);
	/** @brief Called when destruction of a built map begins; asserts the map is built. */
	virtual void MapBeginDestroy(const FGuid& MapId, ULimenProceduralMap* Map);
	/** @brief Clears the built state and destroys the map manager actor. */
	virtual void MapFinishDestroy(const FGuid& MapId, ULimenProceduralMap* Map);
	/** @brief Called when unloading a loaded map begins; asserts the map is loaded. */
	virtual void MapBeginUnload(const FGuid& MapId);
	/** @brief Called after the map instance has been removed; asserts it is no longer loaded. */
	virtual void MapFinishUnload(const FGuid& MapId);
	
	/** @brief Extension point invoked after a map's manager actor is spawned. */
	virtual void MapManagerCreated(const FGuid& MapId, ALimenProceduralMapManager* MapManager);
	
	/** @brief Extension point invoked when the map manager reports players entering the map. */
	virtual void MapEntered(const FGuid& MapId);
	/** @brief Extension point invoked when the map manager reports the map is complete. */
	virtual void MapComplete(const FGuid& MapId);
	
private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FLimenProceduralMapLifecycleTest;
	friend struct FLimenProceduralMapTestAccess;
#endif

	/** @brief Internal state tracked for a single map instance. */
	struct FMapInstance
	{
		/** @brief Creates an empty map instance with default lifecycle state. */
		FMapInstance() = default;
		/** @brief Initializes the instance with its collection group and index. */
		explicit FMapInstance(const FName& InMapGroup, const int32 InMapIndex)
		{
			MapGroup = InMapGroup;
			MapIndex = InMapIndex;
			bIsLoaded = false;
			bIsBuilt = false;
		}
		
		/** @brief Name of the collection this map belongs to. */
		FName MapGroup;
		/** @brief Index of the map within its collection. */
		int32 MapIndex;

		/** @brief Parameter asset used to generate the map. */
		TStrongObjectPtr<UProceduralMapParameters> MapParameters;
		/** @brief Algorithm generating the map data on a worker thread. */
		TStrongObjectPtr<ULimenMapAlgorithm> MapAlgorithm;
		/** @brief Generated map data. */
		TStrongObjectPtr<ULimenProceduralMap> MapData;
		/** @brief Manager actor owning the built world content. */
		TStrongObjectPtr<ALimenProceduralMapManager> MapManager;
		
		/** @brief True once generation has completed and map data is available. */
		bool bIsLoaded = false;
		/** @brief True while the map's world content is built. */
		bool bIsBuilt = false;
		/** @brief True once unloading has started; blocks re-entrant lifecycle operations. */
		bool bIsUnloading = false;
		/** @brief Id of the in-flight build operation; invalid when idle. Used to discard stale callbacks. */
		FGuid BuildOperation;
		/** @brief Id of the in-flight destroy operation; invalid when idle. Used to discard stale callbacks. */
		FGuid DestroyOperation;
	};
	
	/** @brief All tracked map instances, keyed by map id. */
	TMap<FGuid, FMapInstance> MapInstances;
	/** @brief True from EndPlay until the next BeginPlay; blocks new operations and late callbacks. */
	bool bEndingPlay = false;

	/** @brief Bound to AlgorithmFinish to receive generation results from worker threads. */
	ULimenMapAlgorithm::FAlgorithmFinish AlgorithmFinishDelegate;
	/** @brief Handle for the bound algorithm finish delegate. */
	FDelegateHandle AlgorithmFinishDelegateHandle;

	/** @brief Reserved working flag; currently unused. */
	bool bIsWorkingFlag;

	/** @brief Broadcast when a map begins building. */
	FOnMapUpdate OnMapBeginBuild;
	/** @brief Broadcast when a map finishes building. */
	FOnMapUpdate OnMapFinishBuild;
	/** @brief Broadcast when a map begins loading. */
	FOnMapUpdate OnMapBeginLoad;
	/** @brief Broadcast when a map finishes loading. */
	FOnMapUpdate OnMapFinishLoad;
	/** @brief Broadcast when a map fails to load. */
	FOnMapUpdate OnMapLoadFailed;
	/** @brief Broadcast when a map begins unloading. */
	FOnMapUpdate OnMapBeginUnload;
	/** @brief Broadcast when a map finishes unloading. */
	FOnMapUpdate OnMapFinishUnload;
	/** @brief Broadcast when a map begins being destroyed. */
	FOnMapUpdate OnMapBeginDestroy;
	/** @brief Broadcast when a map finishes being destroyed. */
	FOnMapUpdate OnMapFinishDestroy;

	/** @brief Cumulative count of successfully built maps. */
	int32 MapsBuilt;

	/** @brief Loads the parameter asset, creates the algorithm and starts asynchronous generation. */
	void LoadMap_Internal(const FGuid& MapId);
	/** @brief Dispatches StartBuildingMap with a callback that guards against stale operations. */
	void BuildMap_Internal(const FGuid& MapId);
	/** @brief Dispatches StartDestroyingMap with a callback that guards against stale operations. */
	void DestroyMap_Internal(const FGuid& MapId);
	/** @brief Removes the map instance and broadcasts the unload completion. */
	void UnloadMap_Internal(const FGuid& MapId);
	
	/** @brief Handles a generation result; ignores stale requests and removes and reports failed ones. */
	void AlgorithmFinish(bool bSuccess, const FGuid& MapId, ULimenProceduralMap* Map);
	
	/** @brief Pure virtual: implement to build world content for a map, invoking FinishCallback when done. */
	virtual void StartBuildingMap(const FGuid& MapId, const FMapBuildCallback& FinishCallback) PURE_VIRTUAL(ALimenProceduralMapBuilder::StartBuildingMap);
	/** @brief Pure virtual: implement to destroy world content for a map, invoking FinishCallback when done. */
	virtual void StartDestroyingMap(const FGuid& MapId, const FMapBuildCallback& FinishCallback) PURE_VIRTUAL(ALimenProceduralMapBuilder::StartDestroyingMap);
};
