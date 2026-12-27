// Copyright Face Software. All Rights Reserved.


// Implementation of ULimenMapAlgorithm: request validation, worker-thread generation and
// game-thread completion delivery with cooperative cancellation support.

#include "MapBuildAlgorithms/LimenMapAlgorithm.h"

#include "Async/Async.h"
#include "Containers/Ticker.h"
#include "DataAssets/ProceduralMapParameters.h"
#include "HAL/RunnableThread.h"
#include "Maps/LimenProceduralMap.h"
#include "Misc/DataValidation.h"


/** @brief Constructs an algorithm with no active generation request. */
ULimenMapAlgorithm::ULimenMapAlgorithm() : Super()
{
}

/** @brief Cancels worker activity before UObject destruction proceeds. */
void ULimenMapAlgorithm::BeginDestroy()
{
	CancelGeneration();
	Super::BeginDestroy();
}

/** @brief Starts worker-thread generation and retains the callback for game-thread delivery; setup failures are delivered on the next tick. @param MapId Identifier for this request. @param MapParameters Generation settings. @param FinishCallback Callback receiving the result. */
void ULimenMapAlgorithm::CreateMap(const FGuid& MapId, const UProceduralMapParameters* MapParameters, FAlgorithmFinish& FinishCallback)
{
	FAlgorithmFinish Callback = FinishCallback;
	if (!PrepareGeneration(MapId, MapParameters))
	{
		OnAlgorithmFinished = MoveTemp(Callback);
		DeferFailure(MapId);
		return;
	}

	OnAlgorithmFinished = MoveTemp(Callback);
	MapGenerationThread.Reset(FRunnableThread::Create(this, TEXT("MapGenerationThread")));
	if (!MapGenerationThread)
	{
		GeneratedMap.Reset();
		GeneratedMapParameters.Reset();
		DeferFailure(MapId);
	}
}

/** @brief Generates map data synchronously. @param MapId Identifier for this request. @param MapParameters Generation settings. @return Generated data, or nullptr if setup fails or cancellation is requested. */
ULimenProceduralMap* ULimenMapAlgorithm::CreateMap(const FGuid& MapId, const UProceduralMapParameters* MapParameters)
{
	if (!PrepareGeneration(MapId, MapParameters)) { return nullptr; }
	GenerateMap(GeneratedMapParameters.Get(), GeneratedMap.Get());
	GeneratedMapParameters.Reset();

	return !bStopRequested.Load() && IsValid(GeneratedMap.Get()) ? GeneratedMap.Get() : nullptr;
}

/** @brief Stops and joins active generation, then clears its retained request data. */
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

/** @brief Validates and initializes a generation request. @param MapId Request identifier. @param MapParameters Generation settings. @return True when the request is ready to run. */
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

/** @brief Reports a setup failure on the next core ticker tick unless the request is cancelled or superseded first. @param MapId Request identifier. */
void ULimenMapAlgorithm::DeferFailure(const FGuid& MapId)
{
	const TWeakObjectPtr<ULimenMapAlgorithm> WeakThis(this);
	const uint64 Serial = GenerationSerial;
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakThis, Serial, MapId](float)
	{
		ULimenMapAlgorithm* Algorithm = WeakThis.Get();
		if (!Algorithm || Algorithm->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed) ||
			Algorithm->GenerationSerial != Serial) { return false; }

		// Detach the callback before invoking user code, which may start another request.
		FAlgorithmFinish Callback = MoveTemp(Algorithm->OnAlgorithmFinished);
		Callback.ExecuteIfBound(false, MapId, nullptr);
		return false;
	}));
}

/** @brief Initializes the runnable before its worker thread starts. @return True to continue execution. */
bool ULimenMapAlgorithm::Init()
{
	return true;
}

/** @brief Runs the generation implementation on the worker thread. @return Runnable completion code. */
uint32 ULimenMapAlgorithm::Run()
{
	if (!bStopRequested.Load())
	{
		GenerateMap(GeneratedMapParameters.Get(), GeneratedMap.Get());
	}
	return 0;
}

/** @brief Signals the worker to stop cooperatively. */
void ULimenMapAlgorithm::Stop()
{
	bStopRequested.Store(true);
}

/** @brief Schedules validated completion delivery on the game thread. */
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
