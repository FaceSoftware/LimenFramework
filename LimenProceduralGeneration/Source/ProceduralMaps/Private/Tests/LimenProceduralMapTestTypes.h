// Copyright Face Software. All Rights Reserved.

#pragma once

#include "HAL/Event.h"
#include "HAL/PlatformProcess.h"
#include "MapBuilders/LimenProceduralMapBuilder.h"
#include "Misc/DataValidation.h"
#include "LimenProceduralMapTestTypes.generated.h"

UCLASS(Transient, NotBlueprintable)
class ULimenAutomationProceduralMap : public ULimenProceduralMap
{
	GENERATED_BODY()

public:
	TArray<uint32> Samples;
};

struct FLimenAlgorithmThreadState
{
	FEvent* Started = FPlatformProcess::GetSynchEventFromPool(true);
	FEvent* Release = FPlatformProcess::GetSynchEventFromPool(true);
	TAtomic<int32> GenerationCount{0};
	TAtomic<bool> bOffGameThread{false};
	TAtomic<bool> bFinished{false};
	TAtomic<bool> bObservedCancellation{false};
	TAtomic<bool> bTimedOut{false};

	FLimenAlgorithmThreadState() { Release->Trigger(); }
	~FLimenAlgorithmThreadState()
	{
		FPlatformProcess::ReturnSynchEventToPool(Started);
		FPlatformProcess::ReturnSynchEventToPool(Release);
	}
};

UCLASS(Transient, NotBlueprintable)
class ULimenAutomationMapParameters : public UProceduralMapParameters
{
	GENERATED_BODY()

public:
	int32 Seed = 12345;
	int32 SampleCount = 16;
	bool bInvalid = false;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override
	{
		return bInvalid ? EDataValidationResult::Invalid : EDataValidationResult::Valid;
	}
#endif
};

UCLASS(Transient, NotBlueprintable)
class ULimenAutomationMapAlgorithm : public ULimenMapAlgorithm
{
	GENERATED_BODY()

public:
	TSharedPtr<FLimenAlgorithmThreadState, ESPMode::ThreadSafe> State;
	bool bNullMapClass = false;
	bool bAbstractMapClass = false;
	bool bWaitForCancellation = false;

	virtual TSubclassOf<ULimenProceduralMap> GetGeneratedMapClass() const override
	{
		if (bNullMapClass) { return nullptr; }
		return bAbstractMapClass ? ULimenProceduralMap::StaticClass() : ULimenAutomationProceduralMap::StaticClass();
	}

protected:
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

UCLASS(Transient, NotBlueprintable)
class ALimenAutomationMapBuilder : public ALimenProceduralMapBuilder
{
	GENERATED_BODY()

public:
	int32 EnteredCount = 0;
	int32 CompleteCount = 0;
	FGuid EnteredMapId;
	FGuid CompleteMapId;
	bool bDeferBuild = false;
	bool bDeferDestroy = false;
	int32 BuildRequestCount = 0;
	int32 DestroyRequestCount = 0;
	TArray<TFunction<void(bool, ULimenProceduralMap*)>> BuildCallbacks;
	TArray<TFunction<void(bool, ULimenProceduralMap*)>> DestroyCallbacks;

protected:
	virtual void MapEntered(const FGuid& MapId) override
	{
		++EnteredCount;
		EnteredMapId = MapId;
	}

	virtual void MapComplete(const FGuid& MapId) override
	{
		++CompleteCount;
		CompleteMapId = MapId;
	}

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