// Copyright Face Software. All Rights Reserved.


#include "MapBuildAlgorithms/LimenMapAlgorithm.h"

#include "Async/Async.h"
#include "DataAssets/ProceduralMapParameters.h"
#include "HAL/RunnableThread.h"
#include "Maps/LimenProceduralMap.h"
#include "Misc/DataValidation.h"


ULimenMapAlgorithm::ULimenMapAlgorithm() : Super()
{
}

void ULimenMapAlgorithm::BeginDestroy()
{
	CancelGeneration();
	Super::BeginDestroy();
}

void ULimenMapAlgorithm::CreateMap(const FGuid& MapId, const UProceduralMapParameters* MapParameters, FAlgorithmFinish& FinishCallback)
{
	FAlgorithmFinish Callback = FinishCallback;
	if (!PrepareGeneration(MapId, MapParameters))
	{
		Callback.ExecuteIfBound(false, MapId, nullptr);
		return;
	}

	OnAlgorithmFinished = MoveTemp(Callback);
	MapGenerationThread.Reset(FRunnableThread::Create(this, TEXT("MapGenerationThread")));
	if (!MapGenerationThread)
	{
		Callback = MoveTemp(OnAlgorithmFinished);
		GeneratedMap.Reset();
		GeneratedMapParameters.Reset();
		Callback.ExecuteIfBound(false, MapId, nullptr);
	}
}

ULimenProceduralMap* ULimenMapAlgorithm::CreateMap(const FGuid& MapId, const UProceduralMapParameters* MapParameters)
{
	if (!PrepareGeneration(MapId, MapParameters)) { return nullptr; }
	GenerateMap(GeneratedMapParameters.Get(), GeneratedMap.Get());
	GeneratedMapParameters.Reset();

	return !bStopRequested.Load() && IsValid(GeneratedMap.Get()) ? GeneratedMap.Get() : nullptr;
}

void ULimenMapAlgorithm::CancelGeneration()
{
	check(IsInGameThread());
	Stop();
	if (MapGenerationThread)
	{
		MapGenerationThread->WaitForCompletion();
		MapGenerationThread.Reset();
	}
	++GenerationSerial;
	OnAlgorithmFinished.Unbind();
	GeneratedMap.Reset();
	GeneratedMapParameters.Reset();
}

bool ULimenMapAlgorithm::PrepareGeneration(const FGuid& MapId, const UProceduralMapParameters* MapParameters)
{
	CancelGeneration();
	if (!IsValid(this) || HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed) ||
		!MapId.IsValid() || !IsValid(MapParameters) || GetClass() == StaticClass()) { return false; }

	const TSubclassOf<ULimenProceduralMap> MapClass = GetGeneratedMapClass();
	if (!MapClass || MapClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists)) { return false; }

#if WITH_EDITOR
	FDataValidationContext Context;
	if (MapParameters->IsDataValid(Context) == EDataValidationResult::Invalid) { return false; }
#endif

	GeneratedMapId = MapId;
	GeneratedMapParameters.Reset(MapParameters);
	GeneratedMap.Reset(NewObject<ULimenProceduralMap>(this, MapClass));
	bStopRequested.Store(false);
	return GeneratedMap.IsValid();
}

bool ULimenMapAlgorithm::Init()
{
	return true;
}

uint32 ULimenMapAlgorithm::Run()
{
	if (!bStopRequested.Load())
	{
		GenerateMap(GeneratedMapParameters.Get(), GeneratedMap.Get());
	}
	return 0;
}

void ULimenMapAlgorithm::Stop()
{
	bStopRequested.Store(true);
}

void ULimenMapAlgorithm::Exit()
{
	const TWeakObjectPtr<ULimenMapAlgorithm> WeakThis(this);
	const uint64 Serial = GenerationSerial;
	AsyncTask(ENamedThreads::GameThread, [WeakThis, Serial]
	{
		ULimenMapAlgorithm* Algorithm = WeakThis.Get();
		if (!Algorithm || Algorithm->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed) ||
			Algorithm->GenerationSerial != Serial) { return; }

		// Detach request state before invoking user code, which may start another request.
		FAlgorithmFinish Callback = MoveTemp(Algorithm->OnAlgorithmFinished);
		TStrongObjectPtr<ULimenProceduralMap> Map = MoveTemp(Algorithm->GeneratedMap);
		const FGuid MapId = Algorithm->GeneratedMapId;
		Algorithm->GeneratedMapParameters.Reset();
		if (Algorithm->bStopRequested.Load()) { return; }
		const bool bSuccess = IsValid(Map.Get());
		Callback.ExecuteIfBound(bSuccess, MapId, bSuccess ? Map.Get() : nullptr);
	});
}
