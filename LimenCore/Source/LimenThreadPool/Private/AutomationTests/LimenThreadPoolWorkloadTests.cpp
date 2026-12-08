// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Subsystems/LimenThreadPoolSubsystem.h"
#include "Async/TaskGraphInterfaces.h"
#include "HAL/PlatformProcess.h"
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"
#include <atomic>

namespace LimenThreadPoolWorkloads
{
	/** Waits for a predicate to succeed, bounded by a timeout. */
	bool WaitUntil(TFunctionRef<bool()> Predicate, double TimeoutSeconds = 30.0)
	{
		const double Deadline = FPlatformTime::Seconds() + TimeoutSeconds;
		while (!Predicate())
		{
			if (FPlatformTime::Seconds() >= Deadline) return false;
			FPlatformProcess::SleepNoStats(0.001f);
		}
		return true;
	}

	/** Computes a deterministic workload value for a given input and iteration count. */
	uint64 Compute(int32 Index, int32 Iterations)
	{
		uint64 Value = uint64(Index) + 1;
		for (int32 Step = 0; Step < Iterations; ++Step) Value = Value * 6364136223846793005ull + 1442695040888963407ull;
		return Value;
	}

	/** Aggregated counters, results, and queue-latency samples for a workload batch. */
	struct FBatch
	{
		/** Number of jobs that completed. */
		std::atomic<int32> Completed{0};
		/** Whether any job executed on the game thread. */
		std::atomic<bool> OnGameThread{false};
		/** Per-job execution counts. */
		std::atomic<int32> Hits[1024]{};
		/** Per-job queue latency in seconds. */
		double Latency[1024]{};
		/** Per-job deterministic computation results. */
		uint64 Results[1024]{};
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenThreadPoolThroughputTest, "LimenPerformance.Core.ThreadPool.ThroughputAndQueueLatency",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter)

/** Measures worker throughput and queue latency across batch configurations. */
bool FLimenThreadPoolThroughputTest::RunTest(const FString& Parameters)
{
	using namespace LimenThreadPoolWorkloads;
	TStrongObjectPtr<ULimenThreadPoolSubsystem> Pool(NewObject<ULimenThreadPoolSubsystem>(GetTransientOuterForRename(ULimenThreadPoolSubsystem::StaticClass())));
	AddInfo(TEXT("Throughput includes submission, worker callback-enqueue overhead and 1ms completion polling; game-thread callback processing/teardown excluded. Queue latency is AddJob-to-worker-start. Deadlines are hang guards, not performance limits."));
	for (int32 Workers : {1, 2, 4})
	{
		for (int32 Jobs : {128, 1024})
		{
			for (int32 Iterations : {64, 4096})
			{
				Pool->CreateThreadsForTest(Workers);
				const auto Batch = MakeShared<FBatch, ESPMode::ThreadSafe>();
				const double Start = FPlatformTime::Seconds();
				for (int32 Index = 0; Index < Jobs; ++Index)
				{
					const double QueuedAt = FPlatformTime::Seconds();
					Pool->AddJob(TFunction<void()>([Batch, Index, Iterations, QueuedAt]
					{
						if (IsInGameThread()) Batch->OnGameThread = true;
						if (Batch->Hits[Index].fetch_add(1) == 0)
						{
							Batch->Latency[Index] = FPlatformTime::Seconds() - QueuedAt;
							Batch->Results[Index] = Compute(Index, Iterations);
						}
						++Batch->Completed;
					}));
				}
				const bool bCompleted = WaitUntil([Batch, Jobs] { return Batch->Completed.load() >= Jobs; });
				const double Elapsed = FPlatformTime::Seconds() - Start;
				Pool->DestroyThreads();
				FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
				if (!TestTrue(TEXT("Batch completed before hang guard"), bCompleted)) return false;
				TestEqual(TEXT("Exact completion count"), Batch->Completed.load(), Jobs);
				TestFalse(TEXT("Work executes off game thread"), Batch->OnGameThread.load());
				TArray<double> Latencies;
				double Sum = 0.0;
				for (int32 Index = 0; Index < Jobs; ++Index)
				{
					TestEqual(TEXT("Each queued job executes exactly once"), Batch->Hits[Index].load(), 1);
					TestEqual(TEXT("Worker computation is retained"), Batch->Results[Index], Compute(Index, Iterations));
					Latencies.Add(Batch->Latency[Index] * 1000.0);
					Sum += Latencies.Last();
				}
				Latencies.Sort();
				AddInfo(FString::Printf(TEXT("workers=%d jobs=%d iterations/job=%d elapsed_ms=%.3f jobs/s=%.3f queue_mean_ms=%.3f queue_p50_ms=%.3f queue_p95_ms=%.3f queue_max_ms=%.3f"),
					Workers, Jobs, Iterations, Elapsed * 1000.0, Jobs / FMath::Max(Elapsed, 1.e-9), Sum / Jobs,
					Latencies[(Jobs - 1) / 2], Latencies[FMath::CeilToInt(Jobs * 0.95) - 1], Latencies.Last()));
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenThreadPoolChurnTest, "LimenStress.Core.ThreadPool.RepeatedWorkersWithQueuedWork",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::StressFilter)

/** Verifies repeated worker teardown discards queued jobs and allows recreation. */
bool FLimenThreadPoolChurnTest::RunTest(const FString& Parameters)
{
	using namespace LimenThreadPoolWorkloads;
	TStrongObjectPtr<ULimenThreadPoolSubsystem> Pool(NewObject<ULimenThreadPoolSubsystem>(GetTransientOuterForRename(ULimenThreadPoolSubsystem::StaticClass())));
	constexpr int32 Cycles = 32;
	constexpr int32 Jobs = 128;
	const double Start = FPlatformTime::Seconds();
	for (int32 Cycle = 0; Cycle < Cycles; ++Cycle)
	{
		Pool->CreateThreadsForTest(1 + Cycle % 4);
		const auto Batch = MakeShared<FBatch, ESPMode::ThreadSafe>();
		const auto Blockers = MakeShared<std::atomic<int32>, ESPMode::ThreadSafe>(0);
		const auto GateTimedOut = MakeShared<std::atomic<bool>, ESPMode::ThreadSafe>(false);
		const auto Release = MakeShared<std::atomic<bool>, ESPMode::ThreadSafe>(false);
		TSharedPtr<int32, ESPMode::ThreadSafe> Payload = MakeShared<int32, ESPMode::ThreadSafe>(Cycle);
		TWeakPtr<int32, ESPMode::ThreadSafe> WeakPayload = Payload;
		// Occupy every real worker before queuing the teardown workload.
		TArray<TSharedRef<ULimenThreadPoolSubsystem::FPoolWorker, ESPMode::NotThreadSafe>> Workers;
		Pool->ThreadPool.GenerateKeyArray(Workers);
		for (const auto& Worker : Workers)
		{
			TFunction<void()> Block = [Blockers, GateTimedOut, Release]
			{
				++*Blockers;
				if (!WaitUntil([Release] { return Release->load(); })) *GateTimedOut = true;
			};
			Worker->QueueJob(MakeShared<ULimenThreadPoolSubsystem::FUnslicedJob>(Block));
		}
		const bool bEntered = WaitUntil([Blockers, &Workers] { return Blockers->load() == Workers.Num(); });
		TestTrue(TEXT("Every created worker entered active work"), bEntered);
		for (int32 Index = 0; Index < Jobs; ++Index)
		{
			Pool->AddJob(TFunction<void()>([Batch, Payload, Index]
			{
				++Batch->Hits[Index];
				++Batch->Completed;
			}));
		}
		Payload.Reset();
		// Publish the production stop signal before releasing active slices: cancellation
		// must not depend on scheduler timing or the speed of submission/logging.
		for (const auto& Worker : Workers) Worker->Stop();
		*Release = true;
		Pool->DestroyThreads();
		Workers.Reset();
		FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
		TestFalse(TEXT("Active workers did not need deadline escape"), GateTimedOut->load());
		TestEqual(TEXT("Stopped workers discard all pending work"), Batch->Completed.load(), 0);
		TestFalse(TEXT("Teardown releases queued payloads"), WeakPayload.IsValid());
		TestEqual(TEXT("Teardown removes every worker"), Pool->ThreadPool.Num(), 0);
		for (int32 Index = 0; Index < Jobs; ++Index) TestTrue(TEXT("Teardown never executes a queued job twice"), Batch->Hits[Index].load() <= 1);
		const int32 CompletedAtJoin = Batch->Completed.load();
		Pool->CreateThreadsForTest(1);
		const auto Sentinel = MakeShared<std::atomic<int32>, ESPMode::ThreadSafe>(0);
		Pool->AddJob(TFunction<void()>([Sentinel] { ++*Sentinel; }));
		TestTrue(TEXT("Recreated worker accepts new work"), WaitUntil([Sentinel] { return Sentinel->load() == 1; }));
		Pool->DestroyThreads();
		FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
		TestEqual(TEXT("Previous generation cannot execute after join/recreate"), Batch->Completed.load(), CompletedAtJoin);
		AddInfo(FString::Printf(TEXT("cycle=%d workers=%d queued=%d executed_before_join=%d discarded=%d"), Cycle, 1 + Cycle % 4, Jobs, CompletedAtJoin, Jobs - CompletedAtJoin));
	}
	AddInfo(FString::Printf(TEXT("cycles=%d queued/cycle=%d elapsed_ms=%.3f"), Cycles, Jobs, (FPlatformTime::Seconds() - Start) * 1000.0));
	return true;
}

#endif