// Copyright Face Software. All Rights Reserved.

// Automation tests for ULimenMapAlgorithm: delegate ownership, superseded requests,
// cooperative cancellation, destruction safety, parameter lifetimes, determinism and
// scaling/lifecycle stress measurements.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Containers/Ticker.h"
#include "Tests/LimenAutomationTestCompat.h"
#include "Tests/LimenProceduralMapTestTypes.h"
#include "Async/TaskGraphInterfaces.h"
#include "HAL/RunnableThread.h"
#include "UObject/GarbageCollection.h"
#include "../../../Tests/LimenProceduralMetrics.h"

/** @brief Friend access helpers letting tests inspect and join the algorithm's worker thread. */
struct FLimenMapAlgorithmTestAccess
{
	/** @brief Waits for the generation worker thread to finish, if one exists. */
	static void Join(ULimenMapAlgorithm* Algorithm)
	{
		if (Algorithm->MapGenerationThread) { Algorithm->MapGenerationThread->WaitForCompletion(); }
	}

	/** @return True if a generation worker thread handle is currently held. */
	static bool HasThread(ULimenMapAlgorithm* Algorithm) { return Algorithm->MapGenerationThread.IsValid(); }
	/** @return The map object created for the in-flight request, if any. */
	static ULimenProceduralMap* GetPendingMap(ULimenMapAlgorithm* Algorithm) { return Algorithm->GeneratedMap.Get(); }
};

namespace
{
	/** @brief RAII fixture owning an algorithm, its parameters and shared worker state; tears everything down safely. */
	struct FLimenAlgorithmFixture
	{
		/** @brief Algorithm instance owned by this test fixture. */
		TStrongObjectPtr<ULimenAutomationMapAlgorithm> Algorithm{NewObject<ULimenAutomationMapAlgorithm>()};
		/** @brief Parameters shared by requests in the fixture. */
		TStrongObjectPtr<ULimenAutomationMapParameters> Parameters{NewObject<ULimenAutomationMapParameters>()};
		/** @brief Thread-safe state shared with the generation worker. */
		TSharedPtr<FLimenAlgorithmThreadState, ESPMode::ThreadSafe> State = MakeShared<FLimenAlgorithmThreadState, ESPMode::ThreadSafe>();

		/** @brief Connects the algorithm to this fixture's shared worker state. */
		FLimenAlgorithmFixture() { Algorithm->State = State; }
		/** @brief Stops and joins outstanding work, begins object destruction, and drains queued tasks. */
		~FLimenAlgorithmFixture()
		{
			static_cast<FRunnable*>(Algorithm.Get())->Stop();
			State->Release->Trigger();
			FLimenMapAlgorithmTestAccess::Join(Algorithm.Get());
			Algorithm->ConditionalBeginDestroy();
			Drain();
		}

		/** @brief Processes queued game-thread tasks until the task graph is idle. */
		static void Drain() { FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread); }
		/** @brief Releases a gated worker, joins it, and drains its game-thread completion task. */
		void Finish()
		{
			State->Release->Trigger();
			FLimenMapAlgorithmTestAccess::Join(Algorithm.Get());
			Drain();
		}
	};
}

// The completion callback is copied at dispatch; rebinding the caller's delegate does not redirect results.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmDelegateOwnershipTest, "Limen.ProceduralGeneration.Algorithm.OwnsCompletionDelegate",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmDelegateOwnershipTest::RunTest(const FString& Parameters)
{
	int32 Completed = 0;
	int32 Rebound = 0;
	FLimenAlgorithmFixture Fixture;
	const FGuid Id(1, 2, 3, 4);
	ULimenMapAlgorithm::FAlgorithmFinish Callback;
	Callback.BindLambda([&](bool bSuccess, const FGuid& MapId, ULimenProceduralMap* Map)
	{
		++Completed;
		TestTrue(TEXT("Success"), bSuccess);
		TestTrue(TEXT("Request identity preserved"), MapId == Id);
		TestNotNull(TEXT("Generated map"), Map);
		TestTrue(TEXT("Completion runs on game thread"), IsInGameThread());
	});
	Fixture.Algorithm->CreateMap(Id, Fixture.Parameters.Get(), Callback);
	Callback.BindLambda([&](bool, const FGuid&, ULimenProceduralMap*) { ++Rebound; });
	Fixture.Finish();
	TestTrue(TEXT("GenerateMap really ran on a worker"), Fixture.State->bOffGameThread.Load());
	TestEqual(TEXT("Original callback copied at dispatch"), Completed, 1);
	TestEqual(TEXT("Rebinding caller delegate does not redirect result"), Rebound, 0);
	Fixture.Drain();
	TestEqual(TEXT("Completion is delivered once"), Completed, 1);
	return true;
}

// A second request supersedes a queued one; only the replacement delivers its completion.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmSupersededRequestTest, "Limen.ProceduralGeneration.Algorithm.SupersededQueuedCompletion",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmSupersededRequestTest::RunTest(const FString& Parameters)
{
	int32 OldCompleted = 0;
	int32 NewCompleted = 0;
	FLimenAlgorithmFixture Fixture;
	const FGuid NewId(5, 6, 7, 8);
	ULimenMapAlgorithm::FAlgorithmFinish OldCallback;
	ULimenMapAlgorithm::FAlgorithmFinish NewCallback;
	OldCallback.BindLambda([&](bool, const FGuid&, ULimenProceduralMap*) { ++OldCompleted; });
	NewCallback.BindLambda([&](bool bSuccess, const FGuid& Id, ULimenProceduralMap* Map)
	{
		++NewCompleted;
		TestTrue(TEXT("Replacement succeeds"), bSuccess);
		TestTrue(TEXT("Replacement id"), Id == NewId);
		TestNotNull(TEXT("Replacement owns its result"), Map);
	});
	Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get(), OldCallback);
	FLimenMapAlgorithmTestAccess::Join(Fixture.Algorithm.Get());
	Fixture.Algorithm->CreateMap(NewId, Fixture.Parameters.Get(), NewCallback);
	Fixture.Finish();
	TestEqual(TEXT("Superseded completion suppressed"), OldCompleted, 0);
	TestEqual(TEXT("Only replacement delivered"), NewCompleted, 1);
	TestEqual(TEXT("Both requests generated"), Fixture.State->GenerationCount.Load(), 2);
	return true;
}

// Stop() requests cooperative cancellation; the worker observes it and no success is published.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmCancellationTest, "Limen.ProceduralGeneration.Algorithm.StopSuppressesCompletion",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmCancellationTest::RunTest(const FString& Parameters)
{
	int32 Completed = 0;
	FLimenAlgorithmFixture Fixture;
	Fixture.State->Release->Reset();
	Fixture.Algorithm->bWaitForCancellation = true;
	ULimenMapAlgorithm::FAlgorithmFinish Callback;
	Callback.BindLambda([&](bool, const FGuid&, ULimenProceduralMap*) { ++Completed; });
	Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get(), Callback);
	TestTrue(TEXT("Worker reached generation gate"), Fixture.State->Started->Wait(5000));
	static_cast<FRunnable*>(Fixture.Algorithm.Get())->Stop();
	Fixture.Finish();
	TestTrue(TEXT("Worker observes cooperative cancellation"), Fixture.State->bObservedCancellation.Load());
	TestFalse(TEXT("Cancellation does not rely on timeout"), Fixture.State->bTimedOut.Load());
	TestTrue(TEXT("Stopped worker finished before teardown"), Fixture.State->bFinished.Load());
	TestEqual(TEXT("Cancelled request cannot publish success"), Completed, 0);
	return true;
}

// Destroying the algorithm releases its thread handle and suppresses queued completions.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmDestructionTest, "Limen.ProceduralGeneration.Algorithm.DestroySuppressesQueuedCompletion",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmDestructionTest::RunTest(const FString& Parameters)
{
	int32 Completed = 0;
	FLimenAlgorithmFixture Fixture;
	ULimenMapAlgorithm::FAlgorithmFinish Callback;
	Callback.BindLambda([&](bool, const FGuid&, ULimenProceduralMap*) { ++Completed; });
	Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get(), Callback);
	FLimenMapAlgorithmTestAccess::Join(Fixture.Algorithm.Get());
	Fixture.Algorithm->ConditionalBeginDestroy();
	TestFalse(TEXT("Destruction releases joined thread handle"), FLimenMapAlgorithmTestAccess::HasThread(Fixture.Algorithm.Get()));
	Fixture.Drain();
	TestEqual(TEXT("Destroyed algorithm cannot deliver queued completion"), Completed, 0);
	return true;
}

// In-flight requests retain their parameters across GC and release them after completion.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmParametersLifetimeTest, "Limen.ProceduralGeneration.Algorithm.ParametersSurviveWorkerGC",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmParametersLifetimeTest::RunTest(const FString& Parameters)
{
	int32 Completed = 0;
	FLimenAlgorithmFixture Fixture;
	Fixture.State->Release->Reset();
	TWeakObjectPtr<ULimenAutomationMapParameters> WeakParameters(Fixture.Parameters.Get());
	ULimenMapAlgorithm::FAlgorithmFinish Callback;
	Callback.BindLambda([&](bool bSuccess, const FGuid&, ULimenProceduralMap*) { if (bSuccess) { ++Completed; } });
	Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get(), Callback);
	TestTrue(TEXT("Worker reached generation gate"), Fixture.State->Started->Wait(5000));
	Fixture.Parameters.Reset();
	CollectGarbage(RF_NoFlags);
	TestTrue(TEXT("In-flight request retains parameters"), WeakParameters.IsValid());
	Fixture.Finish();
	TestEqual(TEXT("Request completes after collection"), Completed, 1);
	CollectGarbage(RF_NoFlags);
	TestFalse(TEXT("Completion releases parameters"), WeakParameters.IsValid());
	return true;
}

// Destroying an algorithm with an active worker cancels cooperatively and joins before returning.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmActiveDestructionTest, "Limen.ProceduralGeneration.Algorithm.DestroyCancelsAndJoinsActiveWorker",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmActiveDestructionTest::RunTest(const FString& Parameters)
{
	int32 Completed = 0;
	FLimenAlgorithmFixture Fixture;
	Fixture.State->Release->Reset();
	Fixture.Algorithm->bWaitForCancellation = true;
	ULimenMapAlgorithm::FAlgorithmFinish Callback;
	Callback.BindLambda([&](bool, const FGuid&, ULimenProceduralMap*) { ++Completed; });
	Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get(), Callback);
	if (!TestTrue(TEXT("Worker reached generation gate"), Fixture.State->Started->Wait(5000))) { return false; }
	Fixture.Algorithm->ConditionalBeginDestroy();
	TestTrue(TEXT("Destruction requests cooperative cancellation"), Fixture.State->bObservedCancellation.Load());
	TestTrue(TEXT("Destruction joins before returning"), Fixture.State->bFinished.Load());
	TestFalse(TEXT("Destruction does not rely on timeout"), Fixture.State->bTimedOut.Load());
	TestFalse(TEXT("Destruction releases worker handle"), FLimenMapAlgorithmTestAccess::HasThread(Fixture.Algorithm.Get()));
	Fixture.Drain();
	TestEqual(TEXT("Destroyed active request never calls back"), Completed, 0);
	return true;
}

// Synchronous and threaded generation produce identical seeded output; reuse does not corrupt retained results.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmDeterminismTest, "Limen.ProceduralGeneration.Algorithm.SyncThreadedDeterminismAndResultLifetime",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmDeterminismTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<ULimenAutomationProceduralMap> First;
	TStrongObjectPtr<ULimenAutomationProceduralMap> Threaded;
	int32 Completed = 0;
	FLimenAlgorithmFixture Fixture;
	First.Reset(Cast<ULimenAutomationProceduralMap>(Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get())));
	if (!TestNotNull(TEXT("Synchronous result"), First.Get())) { return false; }
	const TArray<uint32> OriginalSamples = First->Samples;
	ULimenMapAlgorithm::FAlgorithmFinish Callback;
	Callback.BindLambda([&](bool bSuccess, const FGuid&, ULimenProceduralMap* Map)
	{
		++Completed;
		TestTrue(TEXT("Threaded generation succeeds"), bSuccess);
		Threaded.Reset(Cast<ULimenAutomationProceduralMap>(Map));
	});
	Fixture.Algorithm->CreateMap(FGuid(5, 6, 7, 8), Fixture.Parameters.Get(), Callback);
	Fixture.Finish();
	TestEqual(TEXT("One threaded completion"), Completed, 1);
	if (!TestNotNull(TEXT("Threaded result"), Threaded.Get())) { return false; }
	TestTrue(TEXT("Same seed gives same sync and threaded output"), Threaded->Samples == OriginalSamples);
	TestTrue(TEXT("Requests have distinct map instances"), Threaded.Get() != First.Get());
	TestFalse(TEXT("Reusing algorithm must not destroy caller-owned result"), First->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed));
	Fixture.Parameters->Seed = 54321;
	ULimenAutomationProceduralMap* Different = Cast<ULimenAutomationProceduralMap>(Fixture.Algorithm->CreateMap(FGuid(9, 10, 11, 12), Fixture.Parameters.Get()));
	if (TestNotNull(TEXT("Different-seed result"), Different))
	{
		TestTrue(TEXT("Different seed changes generated payload"), Different->Samples != OriginalSamples);
	}
	TestTrue(TEXT("Retained result is immutable across reuse"), First->Samples == OriginalSamples);
	TestEqual(TEXT("Generation does not modify input seed"), Fixture.Parameters->Seed, 54321);
	return true;
}

// Invalid requests (null parameters, bad ids, null/abstract map classes) fail without reaching GenerateMap;
// the threaded variant reports the failure on a later tick.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmInvalidRequestTest, "Limen.ProceduralGeneration.Algorithm.InvalidRequestsFailWithoutGeneration",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmInvalidRequestTest::RunTest(const FString& Parameters)
{
	FLimenAlgorithmFixture Fixture;
	TestNull(TEXT("Null parameters rejected synchronously"), Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), nullptr));
	TestNull(TEXT("Typed variant returns null on failure"),
		Fixture.Algorithm->CreateMap<ULimenAutomationProceduralMap>(FGuid(1, 2, 3, 4), nullptr));
	TestNull(TEXT("Invalid id rejected synchronously"), Fixture.Algorithm->CreateMap(FGuid(), Fixture.Parameters.Get()));
	Fixture.Algorithm->bNullMapClass = true;
	TestNull(TEXT("Null map class rejected"), Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get()));
	Fixture.Algorithm->bNullMapClass = false;
	Fixture.Algorithm->bAbstractMapClass = true;
	TestNull(TEXT("Abstract map class rejected"), Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get()));
	Fixture.Algorithm->bAbstractMapClass = false;
#if WITH_EDITOR
	Fixture.Parameters->bInvalid = true;
	TestNull(TEXT("Invalid parameter validation rejected"), Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get()));
	Fixture.Parameters->bInvalid = false;
#endif
	int32 Failed = 0;
	const FGuid Id(1, 2, 3, 4);
	ULimenMapAlgorithm::FAlgorithmFinish Callback;
	Callback.BindLambda([&](bool bSuccess, const FGuid& MapId, ULimenProceduralMap* Map)
	{
		++Failed;
		TestFalse(TEXT("Invalid request reports failure"), bSuccess);
		TestTrue(TEXT("Failure preserves requested id"), MapId == Id);
		TestNull(TEXT("Failure has no map"), Map);
	});
	Fixture.Algorithm->CreateMap(Id, nullptr, Callback);
	TestEqual(TEXT("Failure is not delivered inline"), Failed, 0);
	FTSTicker::GetCoreTicker().Tick(0.f);
	Fixture.Finish();
	TestEqual(TEXT("Invalid request completes exactly once"), Failed, 1);
	Fixture.Algorithm->CreateMap(Id, nullptr, Callback);
	Fixture.Algorithm->CancelGeneration();
	FTSTicker::GetCoreTicker().Tick(0.f);
	TestEqual(TEXT("Cancellation suppresses a pending failure"), Failed, 1);
	TestEqual(TEXT("Invalid inputs never reach GenerateMap"), Fixture.State->GenerationCount.Load(), 0);
	return true;
}

// Baseline-only scaling measurements across seeds and sample counts; reports timings and memory deltas.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmScalingPerformanceTest, "LimenPerformance.ProceduralGeneration.Algorithm.FixedSeedScaling",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter)

bool FLimenAlgorithmScalingPerformanceTest::RunTest(const FString& Parameters)
{
	AddInfo(TEXT("Budget unconfigured: timings and allocation snapshots are observations, not pass/fail limits. Synthetic algorithm workload, not authored-map generation/build."));
	AddInfo(TEXT("GT timings measure blocking API calls, including an intentional worker join; they are not frame-hitch measurements. Allocator/process snapshots are global net changes, not scoped allocation counts or peaks."));
	for (const int32 Seed : {12345, 54321, 104729})
	{
		for (const int32 SampleCount : {256, 4096, 65536})
		{
			CollectGarbage(RF_NoFlags);
			FLimenAlgorithmFixture Fixture;
			Fixture.Parameters->Seed = Seed;
			Fixture.Parameters->SampleCount = SampleCount;
			const FString Label = FString::Printf(TEXT("Algorithm seed=%d samples=%d"), Seed, SampleCount);
			const FLimenProceduralMemorySample Memory;
			double Start = FPlatformTime::Seconds();
			TStrongObjectPtr<ULimenAutomationProceduralMap> Sync(Cast<ULimenAutomationProceduralMap>(
				Fixture.Algorithm->CreateMap(FGuid(1, Seed, SampleCount, 1), Fixture.Parameters.Get())));
			const double SyncGTMs = (FPlatformTime::Seconds() - Start) * 1000.0;
			if (!TestNotNull(TEXT("Synchronous scaling result"), Sync.Get())) { return false; }
			TestEqual(TEXT("Requested payload size"), Sync->Samples.Num(), SampleCount);
			FRandomStream Expected(Seed);
			bool bMatchesSeed = true;
			for (const uint32 Sample : Sync->Samples) { bMatchesSeed &= Sample == Expected.GetUnsignedInt(); }
			TestTrue(TEXT("Scaling workload preserves seeded content"), bMatchesSeed);

			TStrongObjectPtr<ULimenAutomationProceduralMap> Threaded;
			int32 Completed = 0;
			ULimenMapAlgorithm::FAlgorithmFinish Callback;
			Callback.BindLambda([&](bool bSuccess, const FGuid&, ULimenProceduralMap* Map)
			{
				++Completed;
				TestTrue(TEXT("Threaded scaling succeeds on game thread"), bSuccess && IsInGameThread());
				Threaded.Reset(Cast<ULimenAutomationProceduralMap>(Map));
			});
			const double AsyncStart = FPlatformTime::Seconds();
			Fixture.Algorithm->CreateMap(FGuid(2, Seed, SampleCount, 1), Fixture.Parameters.Get(), Callback);
			const double DispatchGTMs = (FPlatformTime::Seconds() - AsyncStart) * 1000.0;
			Start = FPlatformTime::Seconds();
			FLimenMapAlgorithmTestAccess::Join(Fixture.Algorithm.Get());
			const double JoinGTMs = (FPlatformTime::Seconds() - Start) * 1000.0;
			Start = FPlatformTime::Seconds();
			Fixture.Drain();
			const double DrainGTMs = (FPlatformTime::Seconds() - Start) * 1000.0;
			const double AsyncWallMs = (FPlatformTime::Seconds() - AsyncStart) * 1000.0;
			TestEqual(TEXT("One completion per scaling request"), Completed, 1);
			if (!TestNotNull(TEXT("Threaded scaling result"), Threaded.Get())) { return false; }
			TestTrue(TEXT("Sync and threaded payloads match"), Sync->Samples == Threaded->Samples);
			TestTrue(TEXT("Generation used a worker"), Fixture.State->bOffGameThread.Load());
			AddInfo(FString::Printf(TEXT("%s SyncGTBlockMs=%.3f DispatchGTBlockMs=%.3f JoinGTBlockMs=%.3f DrainGTBlockMs=%.3f AsyncWallMs=%.3f SyncPayloadAllocatedBytes=%llu ThreadedPayloadAllocatedBytes=%llu"),
				*Label, SyncGTMs, DispatchGTMs, JoinGTMs, DrainGTMs, AsyncWallMs,
				static_cast<unsigned long long>(Sync->Samples.GetAllocatedSize()), static_cast<unsigned long long>(Threaded->Samples.GetAllocatedSize())));
			Memory.Report(*this, Label);
			Fixture.Algorithm->CancelGeneration();
			TestFalse(TEXT("Scaling cleanup releases worker handle"), FLimenMapAlgorithmTestAccess::HasThread(Fixture.Algorithm.Get()));
		}
	}
	return true;
}

// 64 cycles of generate/cancel/destroy; asserts worker handles and tracked UObjects recover after GC.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmRepeatedLifecycleStressTest, "LimenStress.ProceduralGeneration.Algorithm.RepeatedGenerateCancelDestroy",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::StressFilter)

bool FLimenAlgorithmRepeatedLifecycleStressTest::RunTest(const FString& Parameters)
{
	const FLimenProceduralMemorySample Memory;
	for (int32 Cycle = 0; Cycle < 64; ++Cycle)
	{
		const int32 Seed = 1009 + Cycle * 7919;
		AddInfo(FString::Printf(TEXT("Lifecycle cycle=%d seed=%d"), Cycle, Seed));
		TArray<TWeakObjectPtr<UObject>> Retired;
		TWeakPtr<FLimenAlgorithmThreadState, ESPMode::ThreadSafe> WeakState;
		{
			int32 Completed = 0;
			int32 StaleCompleted = 0;
			FLimenAlgorithmFixture Fixture;
			Fixture.Parameters->Seed = Seed;
			WeakState = Fixture.State;
			Retired.Add(Fixture.Algorithm.Get());
			Retired.Add(Fixture.Parameters.Get());
			ULimenMapAlgorithm::FAlgorithmFinish Callback;
			Callback.BindLambda([&](bool bSuccess, const FGuid& Id, ULimenProceduralMap* Map)
			{
				++Completed;
				TestTrue(TEXT("Replacement completion succeeds on game thread"), bSuccess && IsInGameThread());
				TestTrue(TEXT("Replacement identity"), Id == FGuid(2, Seed, 1, 1));
				ULimenAutomationProceduralMap* Generated = Cast<ULimenAutomationProceduralMap>(Map);
				if (TestNotNull(TEXT("Replacement payload"), Generated))
				{
					FRandomStream Expected(Seed);
					TestEqual(TEXT("Replacement sample count"), Generated->Samples.Num(), 16);
					bool bMatchesSeed = true;
					for (const uint32 Sample : Generated->Samples) { bMatchesSeed &= Sample == Expected.GetUnsignedInt(); }
					TestTrue(TEXT("Replacement content belongs to this seed"), bMatchesSeed);
				}
			});
			ULimenMapAlgorithm::FAlgorithmFinish StaleCallback;
			StaleCallback.BindLambda([&](bool, const FGuid&, ULimenProceduralMap*) { ++StaleCompleted; });
			Fixture.Algorithm->CreateMap(FGuid(1, Seed, 1, 1), Fixture.Parameters.Get(), StaleCallback);
			Retired.Add(FLimenMapAlgorithmTestAccess::GetPendingMap(Fixture.Algorithm.Get()));
			FLimenMapAlgorithmTestAccess::Join(Fixture.Algorithm.Get());
			Fixture.Algorithm->CreateMap(FGuid(2, Seed, 1, 1), Fixture.Parameters.Get(), Callback);
			Retired.Add(FLimenMapAlgorithmTestAccess::GetPendingMap(Fixture.Algorithm.Get()));
			Fixture.Finish();
			TestEqual(TEXT("Queued stale result suppressed on reuse"), StaleCompleted, 0);
			TestEqual(TEXT("Replacement delivered exactly once"), Completed, 1);
			Fixture.Algorithm->CancelGeneration();
			TestFalse(TEXT("Completed worker handle released by cancellation"), FLimenMapAlgorithmTestAccess::HasThread(Fixture.Algorithm.Get()));

			for (const bool bDestroy : {false, true})
			{
				Fixture.State->Started->Reset();
				Fixture.State->Release->Reset();
				Fixture.State->bFinished.Store(false);
				Fixture.State->bObservedCancellation.Store(false);
				Fixture.Algorithm->bWaitForCancellation = true;
				Fixture.Algorithm->CreateMap(FGuid(3, Seed, bDestroy ? 2 : 1, 1), Fixture.Parameters.Get(), StaleCallback);
				Retired.Add(FLimenMapAlgorithmTestAccess::GetPendingMap(Fixture.Algorithm.Get()));
				if (!TestTrue(TEXT("Active worker reaches cancellation gate"), Fixture.State->Started->Wait(5000))) { return false; }
				if (bDestroy) { Fixture.Algorithm->ConditionalBeginDestroy(); }
				else { Fixture.Algorithm->CancelGeneration(); }
				TestTrue(TEXT("Cancellation is cooperative"), Fixture.State->bObservedCancellation.Load());
				TestTrue(TEXT("Worker finished before cancel/destroy returned"), Fixture.State->bFinished.Load());
				TestFalse(TEXT("Worker did not escape using timeout"), Fixture.State->bTimedOut.Load());
				TestFalse(TEXT("Cancel/destroy released thread handle"), FLimenMapAlgorithmTestAccess::HasThread(Fixture.Algorithm.Get()));
				Fixture.Drain();
				TestEqual(TEXT("Cancelled/destroyed request cannot publish stale result"), StaleCompleted, 0);
			}
			TestEqual(TEXT("All four real workers ran"), Fixture.State->GenerationCount.Load(), 4);
		}
		CollectGarbage(RF_NoFlags);
		for (const TWeakObjectPtr<UObject>& Object : Retired)
		{
			TestFalse(TEXT("Algorithm, parameters and generated maps recover after GC"), Object.IsValid(true, true));
		}
		TestFalse(TEXT("Shared worker state releases pooled events"), WeakState.IsValid());
	}
	Memory.Report(*this, TEXT("Algorithm lifecycle stress recovery"));
	AddInfo(TEXT("64 fixed seeds, 256 workers; all worker handles and tracked UObjects must recover. Allocator/process snapshots are informational because caches need not return pages to the OS. Budget unconfigured."));
	return true;
}

#endif