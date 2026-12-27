// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "HAL/Runnable.h"
#include "UObject/Linker.h"
#include "DataAssets/ProceduralMapParameters.h"
#include "Maps/LimenProceduralMap.h"
#include "LimenMapAlgorithm.generated.h"


/**
 * @brief Asynchronous map generation algorithm running on a worker thread.
 * Validates requests, creates the generated map object and runs GenerateMap off the
 * game thread, delivering results through FAlgorithmFinish back on the game thread.
 */
UCLASS(NotBlueprintable, NotBlueprintType)
class PROCEDURALMAPS_API ULimenMapAlgorithm : public UObject, public FRunnable
{
	GENERATED_BODY()

public:
	/** @brief Completion callback invoked on the game thread with the generation result. */
	DECLARE_DELEGATE_ThreeParams(FAlgorithmFinish, bool /* bSuccess */,
								 const FGuid& /* MapId */,
								 ULimenProceduralMap* /* Map */);

	/** @brief Default constructor. */
	ULimenMapAlgorithm();
	/** @brief Cancels any in-flight generation before the object is destroyed. */
	virtual void BeginDestroy() override;
	
	/**
	 * @brief Starts asynchronous map generation on a worker thread.
	 * @param MapId Id identifying the requested map.
	 * @param MapParameters Parameters used to generate the map.
	 * @param FinishCallback Invoked on the game thread when generation completes or fails.
	 * @note The callback never runs before this call returns. Failures detected while starting the
	 * request (invalid input or thread creation failure) are reported on the next tick.
	 * CancelGeneration, or a newer request on this object, suppresses a pending callback.
	 */
	void CreateMap(const FGuid& MapId, const UProceduralMapParameters* MapParameters, FAlgorithmFinish& FinishCallback);
	/**
	 * @brief Generates a map synchronously on the calling thread.
	 * @param MapId Id identifying the requested map.
	 * @param MapParameters Parameters used to generate the map.
	 * @return The generated map, or nullptr on failure or cancellation.
	 */
	ULimenProceduralMap* CreateMap(const FGuid& MapId, const UProceduralMapParameters* MapParameters);
	/**
	 * @brief Cancels any in-flight generation and releases request state.
	 * Game-thread only; suppresses the completion callback and joins the worker thread before returning.
	 */
	void CancelGeneration();

	/**
	 * @brief Synchronous typed variant of CreateMap.
	 * @tparam T Expected map class, derived from ULimenProceduralMap.
	 * @return The generated map cast to T, or nullptr on failure.
	 */
	template<typename T>
	T* CreateMap(const FGuid& MapId, const UProceduralMapParameters* MapParameters)
	{
		ULimenProceduralMap* OutMap = CreateMap(MapId, MapParameters);
		return Cast<T>(OutMap);
	}
	
	/** @brief Pure virtual: returns the ULimenProceduralMap subclass this algorithm generates. */
	virtual TSubclassOf<ULimenProceduralMap> GetGeneratedMapClass() const PURE_VIRTUAL(ULimenMapAlgorithm::GetGeneratedMapClass, return nullptr;)
	
protected:
	/**
	 * @brief True when cancellation has been requested.
	 * Long-running generators can poll this to finish cancellation promptly.
	 */
	bool IsCancellationRequested() const { return bStopRequested.Load(); }

	/**
	 * @brief Override to generate the map with the given parameters.
	 * Runs on a new thread.
	 * @param MapParameters The parameters for the map generation.
	 * @param OutGeneratedMap A pointer to the generated map.
	 */
	virtual void GenerateMap(const UProceduralMapParameters* MapParameters, ULimenProceduralMap* OutGeneratedMap) PURE_VIRTUAL(ULimenMapAlgorithm::GenerateMap);

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend struct FLimenMapAlgorithmTestAccess;
	friend struct FLimenTransientContentTestAccess;
#endif

	/** @brief Map object created for the current request. */
	TStrongObjectPtr<ULimenProceduralMap> GeneratedMap;
	/** @brief Parameters retained for the duration of the current request. */
	TStrongObjectPtr<const UProceduralMapParameters> GeneratedMapParameters;

	/** @brief Id of the map being generated. */
	FGuid GeneratedMapId;
	/** @brief Completion callback for the current request. */
	FAlgorithmFinish OnAlgorithmFinished;
	/** @brief Incremented on every cancellation to discard stale completion tasks. */
	uint64 GenerationSerial = 0;
	/** @brief Set when cancellation is requested; observed by the worker thread. */
	TAtomic<bool> bStopRequested{false};
	
	/** @brief Worker thread running GenerateMap, if any. */
	TUniquePtr<FRunnableThread> MapGenerationThread;
	/** @brief Validates a request and prepares generated objects; returns false when the request is invalid. */
	bool PrepareGeneration(const FGuid& MapId, const UProceduralMapParameters* MapParameters);
	/** @brief Delivers a failure for the current request through OnAlgorithmFinished on the next tick. */
	void DeferFailure(const FGuid& MapId);
	
	/** @brief FRunnable hook; nothing to initialize. */
	bool Init() final override;
	/** @brief Worker entry point; runs GenerateMap unless cancellation was requested. */
	uint32 Run() final override;
	/** @brief Requests cooperative cancellation of the running generation. */
	void Stop() final override;
	/** @brief Posts the completion callback to the game thread, discarding stale or cancelled results. */
	void Exit() final override;
};
