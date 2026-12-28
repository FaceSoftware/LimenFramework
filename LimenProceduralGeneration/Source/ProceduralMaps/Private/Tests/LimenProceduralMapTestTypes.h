// Copyright Face Software. All Rights Reserved.

#pragma once

#include "HAL/Event.h"
#include "HAL/PlatformProcess.h"
#include "MapBuilders/LimenProceduralMapBuilder.h"
#include "Misc/DataValidation.h"
#include "LimenProceduralMapTestTypes.generated.h"

/** @brief Test map data holding randomly generated sample values. */
UCLASS(Transient, NotBlueprintable)
class ULimenAutomationProceduralMap : public ULimenProceduralMap
{
	GENERATED_BODY()

public:
	/** @brief Seeded random samples produced by the test algorithm. */
	TArray<uint32> Samples;
};

/** @brief Synchronization state shared between tests and the generation worker thread. */
struct FLimenAlgorithmThreadState
{
	/** @brief Triggered when the worker reaches its gate inside GenerateMap. */
	FEvent* Started = FPlatformProcess::GetSynchEventFromPool(true);
	/** @brief Used by tests to release a blocked worker; triggered by default. */
	FEvent* Release = FPlatformProcess::GetSynchEventFromPool(true);
	/** @brief Number of GenerateMap invocations observed so far. */
	TAtomic<int32> GenerationCount{0};
	/** @brief True if the last generation ran off the game thread. */
	TAtomic<bool> bOffGameThread{false};
	/** @brief True once the worker has finished its generation pass. */
	TAtomic<bool> bFinished{false};
	/** @brief True if the worker observed a cancellation request before timing out. */
	TAtomic<bool> bObservedCancellation{false};
	/** @brief True if the worker escaped its gate via timeout rather than cancellation. */
	TAtomic<bool> bTimedOut{false};

	/** @brief Starts with the release event triggered so workers do not block by default. */
	FLimenAlgorithmThreadState() { Release->Trigger(); }
	/** @brief Returns the pooled synchronization events. */
	~FLimenAlgorithmThreadState()
	{
		FPlatformProcess::ReturnSynchEventToPool(Started);
		FPlatformProcess::ReturnSynchEventToPool(Release);
	}
};

/** @brief Test parameters for deterministic map generation. */
UCLASS(Transient, NotBlueprintable)
class ULimenAutomationMapParameters : public UProceduralMapParameters
{
	GENERATED_BODY()

public:
	/** @brief Seed for the deterministic sample random stream. */
	int32 Seed = 12345;
	/** @brief Number of samples to generate. */
	int32 SampleCount = 16;
	/** @brief When true, data validation reports the parameters as invalid (editor builds). */
	bool bInvalid = false;
	/** @brief Algorithm class selected by these parameters. */
	TSubclassOf<ULimenMapAlgorithm> AlgorithmClass = ULimenMapAlgorithm::StaticClass();

	/** @brief Returns the configured algorithm class. */
	virtual TSubclassOf<ULimenMapAlgorithm> GetGenerationAlgorithm() const override { return AlgorithmClass; }

#if WITH_EDITOR
	/** @brief Reports validity based on the bInvalid test flag. */
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override
	{
		return bInvalid ? EDataValidationResult::Invalid : EDataValidationResult::Valid;
	}
#endif
};

/** @brief Test algorithm generating seeded samples with configurable failure and cancellation behavior. */
UCLASS(Transient, NotBlueprintable)
class ULimenAutomationMapAlgorithm : public ULimenMapAlgorithm
{
	GENERATED_BODY()

public:
	/** @brief Shared state used by tests to observe worker behavior and synchronize gates. */
	TSharedPtr<FLimenAlgorithmThreadState, ESPMode::ThreadSafe> State;
	/** @brief When true, GetGeneratedMapClass returns nullptr to exercise rejection paths. */
	bool bNullMapClass = false;
	/** @brief When true, GetGeneratedMapClass returns the abstract base map class. */
	bool bAbstractMapClass = false;
	/** @brief When true, GenerateMap blocks until cancellation is requested or times out. */
	bool bWaitForCancellation = false;

	/** @brief Returns the test map class, or nullptr/abstract variants when configured to do so. */
	virtual TSubclassOf<ULimenProceduralMap> GetGeneratedMapClass() const override
	{
		if (bNullMapClass) { return nullptr; }
		return bAbstractMapClass ? ULimenProceduralMap::StaticClass() : ULimenAutomationProceduralMap::StaticClass();
	}

protected:
	/** @brief Fills the map with seeded samples, then gates on the shared state for cancellation tests. */
	virtual void GenerateMap(const UProceduralMapParameters* MapParameters, ULimenProceduralMap* OutGeneratedMap) override
	{
		const TSharedPtr<FLimenAlgorithmThreadState, ESPMode::ThreadSafe> ThreadState = State;
		++ThreadState->GenerationCount;
		ThreadState->bOffGameThread.Store(!IsInGameThread());
		FRandomStream Random(CastChecked<ULimenAutomationMapParameters>(MapParameters)->Seed);
		ULimenAutomationProceduralMap* Map = CastChecked<ULimenAutomationProceduralMap>(OutGeneratedMap);
		const int32 SampleCount = CastChecked<ULimenAutomationMapParameters>(MapParameters)->SampleCount;
		for (int32 Index = 0; Index < SampleCount; ++Index) { Map->Samples.Add(Random.GetUnsignedInt()); }
		ThreadState->Started->Trigger();
		if (bWaitForCancellation)
		{
			const double Deadline = FPlatformTime::Seconds() + 5.0;
			while (!IsCancellationRequested() && FPlatformTime::Seconds() < Deadline)
			{
				ThreadState->Release->Wait(1);
			}
			ThreadState->bObservedCancellation.Store(IsCancellationRequested());
			ThreadState->bTimedOut.Store(!IsCancellationRequested());
		}
		else
		{
			ThreadState->bTimedOut.Store(!ThreadState->Release->Wait(5000));
		}
		ThreadState->bFinished.Store(true);
	}
};

/** @brief Test algorithm whose requests always fail inside CreateMap. */
UCLASS(Transient, NotBlueprintable)
class ULimenFailingMapAlgorithm : public ULimenMapAlgorithm
{
	GENERATED_BODY()

public:
	/** @brief Returns no map class so the request is rejected. */
	virtual TSubclassOf<ULimenProceduralMap> GetGeneratedMapClass() const override { return nullptr; }
};

/** @brief Test builder recording lifecycle notifications and deferring build/destroy callbacks. */
UCLASS(Transient, NotBlueprintable)
class ALimenAutomationMapBuilder : public ALimenProceduralMapBuilder
{
	GENERATED_BODY()

public:
	/** @brief Number of entered notifications received from map managers. */
	int32 EnteredCount = 0;
	/** @brief Number of complete notifications received from map managers. */
	int32 CompleteCount = 0;
	/** @brief Id of the last map that reported an entry. */
	FGuid EnteredMapId;
	/** @brief Id of the last map that reported completion. */
	FGuid CompleteMapId;
	/** @brief When true, build finish callbacks are stored instead of invoked immediately. */
	bool bDeferBuild = false;
	/** @brief When true, destroy finish callbacks are stored instead of invoked immediately. */
	bool bDeferDestroy = false;
	/** @brief Number of build requests dispatched to StartBuildingMap. */
	int32 BuildRequestCount = 0;
	/** @brief Number of destroy requests dispatched to StartDestroyingMap. */
	int32 DestroyRequestCount = 0;
	/** @brief Deferred build finish callbacks awaiting manual invocation by tests. */
	TArray<TFunction<void(bool, ULimenProceduralMap*)>> BuildCallbacks;
	/** @brief Deferred destroy finish callbacks awaiting manual invocation by tests. */
	TArray<TFunction<void(bool, ULimenProceduralMap*)>> DestroyCallbacks;

protected:
	/** @brief Records the entered notification count and map id. */
	virtual void MapEntered(const FGuid& MapId) override
	{
		++EnteredCount;
		EnteredMapId = MapId;
	}

	/** @brief Records the complete notification count and map id. */
	virtual void MapComplete(const FGuid& MapId) override
	{
		++CompleteCount;
		CompleteMapId = MapId;
	}

	/** @brief Counts the request and either completes immediately or defers via bDeferBuild. */
	virtual void StartBuildingMap(const FGuid& MapId, const FMapBuildCallback& FinishCallback) override
	{
		++BuildRequestCount;
		if (bDeferBuild)
		{
			BuildCallbacks.Add(FinishCallback);
			return;
		}
		FinishCallback(true, GetMapData(MapId));
	}

	/** @brief Counts the request and either completes immediately or defers via bDeferDestroy. */
	virtual void StartDestroyingMap(const FGuid& MapId, const FMapBuildCallback& FinishCallback) override
	{
		++DestroyRequestCount;
		if (bDeferDestroy)
		{
			DestroyCallbacks.Add(FinishCallback);
			return;
		}
		FinishCallback(true, GetMapData(MapId));
	}
};