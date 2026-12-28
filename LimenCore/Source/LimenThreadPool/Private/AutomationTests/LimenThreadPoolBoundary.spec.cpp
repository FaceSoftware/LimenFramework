#include "Subsystems/LimenThreadPoolSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Async/Async.h"
#include "Async/TaskGraphInterfaces.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTLS.h"
#include "Misc/AutomationTest.h"

namespace LimenThreadPoolTests
{
	/** Waits until a predicate succeeds or the timeout expires. */
	bool WaitUntil(TFunctionRef<bool()> Predicate, double TimeoutSeconds = 3.0)
	{
		const double Deadline = FPlatformTime::Seconds() + TimeoutSeconds;
		while (!Predicate())
		{
			if (FPlatformTime::Seconds() >= Deadline) return false;
			FPlatformProcess::SleepNoStats(0.001f);
		}
		return true;
	}

	/** Thread-safe observations shared by worker-boundary test jobs and callbacks. */
	struct FWorkerState
	{
		/** Signals that a worker has entered the blocking test function. */
		std::atomic<bool> Entered{false};
		/** Releases workers waiting at the test synchronization gate. */
		std::atomic<bool> Release{false};
		/** Signals that the test worker function returned. */
		std::atomic<bool> Returned{false};
		/** Records whether a test wait reached its deadline. */
		std::atomic<bool> TimedOut{false};
		/** Records whether worker work ran on the game thread. */
		std::atomic<bool> WorkerOnGameThread{false};
		/** Records whether a dispatched callback ran on the game thread. */
		std::atomic<bool> CallbackOnGameThread{false};
		/** Records whether a slice received a non-positive budget. */
		std::atomic<bool> InvalidBudget{false};
		/** Records whether the published queue count became negative. */
		std::atomic<bool> NegativeQueueCount{false};
		/** Signals that the lifetime test job was destroyed. */
		std::atomic<bool> Destroyed{false};
		/** Records whether destruction occurred on the game thread. */
		std::atomic<bool> DestructionOnGameThread{false};
		/** Counts ordinary worker calls. */
		std::atomic<int32> Calls{0};
		/** Counts game-thread callbacks. */
		std::atomic<int32> Callbacks{0};
		/** Counts calls to a rebound function that should not execute. */
		std::atomic<int32> ReboundCalls{0};
		/** Counts executed slices. */
		std::atomic<int32> Slices{0};
		/** Per-index execution counters for exactly-once checks. */
		std::atomic<int32> Hits[128]{};
	};

	/** Slice job whose destruction thread and execution count are observable. */
	struct FLifetimeJob final : ULimenThreadPoolSubsystem::ISliceJob
	{
		/** Creates a lifetime job backed by shared test observations. */
		explicit FLifetimeJob(const TSharedRef<FWorkerState, ESPMode::ThreadSafe>& InState) : State(InState) {}
		/** Records destruction and the thread on which it occurs. */
		virtual ~FLifetimeJob() override
		{
			State->DestructionOnGameThread = IsInGameThread();
			State->Destroyed = true;
		}
		/** Records one slice and completes the job. */
		virtual bool ExecuteSlice(double BudgetSeconds) override
		{
			++State->Calls;
			return true;
		}
		/** Shared observations retained for the job lifetime. */
		TSharedRef<FWorkerState, ESPMode::ThreadSafe> State;
	};
}

BEGIN_DEFINE_SPEC(FThreadPoolBoundarySpec, "Limen.Core.ThreadPool.Boundary",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
	/** Thread-pool subsystem exercised by each boundary scenario. */
	ULimenThreadPoolSubsystem* Pool = nullptr;
END_DEFINE_SPEC(FThreadPoolBoundarySpec)

void FThreadPoolBoundarySpec::Define()
{
	using namespace LimenThreadPoolTests;

	BeforeEach([this]
	{
		Pool = NewObject<ULimenThreadPoolSubsystem>(GetTransientOuterForRename(ULimenThreadPoolSubsystem::StaticClass()));
		Pool->AddToRoot();
		Pool->CreateThreadsForTest(1);
	});

	AfterEach([this]
	{
		Pool->DestroyThreads();
		FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
		Pool->RemoveFromRoot();
		Pool = nullptr;
	});

	It(TEXT("OwnedFunctionWorkerAndGameThreadCallback"), [this]
	{
		const auto State = MakeShared<FWorkerState, ESPMode::ThreadSafe>();
		TFunction<void()> Function = [State]
		{
			State->WorkerOnGameThread = IsInGameThread();
			State->Entered = true;
			if (!WaitUntil([State] { return State->Release.load(); }, 2.0)) State->TimedOut = true;
			++State->Calls;
			AsyncTask(ENamedThreads::GameThread, [State]
			{
				State->CallbackOnGameThread = IsInGameThread();
				++State->Callbacks;
			});
			State->Returned = true;
		};
		Pool->AddJob(Function);
		Function = [State] { ++State->ReboundCalls; };
		TestTrue(TEXT("A real worker entered the owned function"), WaitUntil([State] { return State->Entered.load(); }));
		State->Release = true;
		TestTrue(TEXT("Worker finished within deadline"), WaitUntil([State] { return State->Returned.load(); }));
		Pool->DestroyThreads();
		TestEqual(TEXT("Original function ran once"), State->Calls.load(), 1);
		TestEqual(TEXT("Rebinding caller function did not replace queued work"), State->ReboundCalls.load(), 0);
		TestFalse(TEXT("Work ran off the game thread"), State->WorkerOnGameThread.load());
		TestFalse(TEXT("Worker never needed its deadline escape"), State->TimedOut.load());
		TestEqual(TEXT("Callback does not run inline on worker"), State->Callbacks.load(), 0);
		FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
		TestEqual(TEXT("Queued callback survives pool teardown and runs once"), State->Callbacks.load(), 1);
		TestTrue(TEXT("Explicit callback dispatch runs on game thread"), State->CallbackOnGameThread.load());
	});

	It(TEXT("CompletedJobReferenceReleasedOnGameThread"), [this]
	{
		const auto State = MakeShared<FWorkerState, ESPMode::ThreadSafe>();
		TSharedPtr<FLifetimeJob> Job = MakeShared<FLifetimeJob>(State);
		Pool->AddJob(StaticCastSharedRef<ULimenThreadPoolSubsystem::ISliceJob>(Job.ToSharedRef()));
		TestTrue(TEXT("Shared job ran on worker"), WaitUntil([State] { return State->Calls.load() == 1; }));
		Job.Reset();
		Pool->DestroyThreads();
		TestFalse(TEXT("Worker did not destroy the caller's non-thread-safe job reference"), State->Destroyed.load());
		FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
		TestTrue(TEXT("Completed job is released without retaining it until subsystem destruction"), State->Destroyed.load());
		TestTrue(TEXT("Final reference is released on game thread"), State->DestructionOnGameThread.load());
	});

	It(TEXT("ConcurrentSubmissionAndReslicing"), [this]
	{
		const auto State = MakeShared<FWorkerState, ESPMode::ThreadSafe>();
		auto* Worker = &Pool->ThreadPool.CreateConstIterator().Key().Get();
		const double Deadline = FPlatformTime::Seconds() + 3.0;
		Pool->AddJob(TFunction<bool(double)>([State, Deadline, Worker](double Budget)
		{
			if (Worker->GetQueuedJobsCount() < 0) State->NegativeQueueCount = true;
			if (IsInGameThread()) State->WorkerOnGameThread = true;
			if (Budget <= 0.0) State->InvalidBudget = true;
			if (FPlatformTime::Seconds() >= Deadline)
			{
				State->TimedOut = true;
				return true;
			}
			FPlatformProcess::SleepNoStats(0.0001f);
			return ++State->Slices >= 256;
		}));
		TestTrue(TEXT("Sliced work started before further submissions"), WaitUntil([State] { return State->Slices.load() > 0; }));
		for (int32 Index = 0; Index < 128; ++Index)
		{
			Pool->AddJob(TFunction<void()>([State, Index, Worker]
			{
				if (Worker->GetQueuedJobsCount() < 0) State->NegativeQueueCount = true;
				++State->Hits[Index];
				++State->Calls;
			}));
			FPlatformProcess::SleepNoStats(0.0001f);
		}
		TestTrue(TEXT("All submissions and repeated slices finish within deadline"), WaitUntil([State]
		{
			return State->Calls.load() == 128 && State->Slices.load() == 256;
		}));
		Pool->DestroyThreads();
		for (int32 Index = 0; Index < 128; ++Index)
		{
			TestEqual(FString::Printf(TEXT("Submission %d executes exactly once"), Index), State->Hits[Index].load(), 1);
		}
		TestEqual(TEXT("No extra slices after completion"), State->Slices.load(), 256);
		TestFalse(TEXT("Slicing stayed on worker"), State->WorkerOnGameThread.load());
		TestFalse(TEXT("Slice budget is positive"), State->InvalidBudget.load());
		TestFalse(TEXT("Published queue count never becomes negative"), State->NegativeQueueCount.load());
		TestFalse(TEXT("Sliced job completed without deadline escape"), State->TimedOut.load());
	});

	It(TEXT("MultipleWorkersExecuteConcurrently"), [this]
	{
		Pool->DestroyThreads();
		Pool->CreateThreadsForTest(2);
		const auto State = MakeShared<FWorkerState, ESPMode::ThreadSafe>();
		for (int32 Index = 0; Index < 8; ++Index)
		{
			Pool->AddJob(TFunction<void()>([State, Index]
			{
				State->Hits[Index] = static_cast<int32>(FPlatformTLS::GetCurrentThreadId());
				++State->Calls;
				if (!WaitUntil([State] { return State->Release.load(); }, 2.0)) State->TimedOut = true;
			}));
		}
		TestTrue(TEXT("Two workers entered before either job was released"), WaitUntil([State] { return State->Calls.load() >= 2; }, 1.0));
		State->Release = true;
		TestTrue(TEXT("All workers finish within deadline"), WaitUntil([State] { return State->Calls.load() == 8; }));
		Pool->DestroyThreads();
		TSet<int32> WorkerIds;
		for (int32 Index = 0; Index < 8; ++Index) WorkerIds.Add(State->Hits[Index].load());
		TestEqual(TEXT("Two distinct OS workers executed jobs"), WorkerIds.Num(), 2);
		TestFalse(TEXT("Workers did not require deadline escape"), State->TimedOut.load());
	});

	It(TEXT("BusyWorkerIsNotSelectedWhileAnotherIsIdle"), [this]
	{
		Pool->DestroyThreads();
		Pool->CreateThreadsForTest(2);
		const auto State = MakeShared<FWorkerState, ESPMode::ThreadSafe>();
		Pool->AddJob(TFunction<void()>([State]
		{
			State->Hits[0] = static_cast<int32>(FPlatformTLS::GetCurrentThreadId());
			State->Entered = true;
			if (!WaitUntil([State] { return State->Release.load(); }, 2.0)) State->TimedOut = true;
		}));
		TestTrue(TEXT("First worker is busy inside a job"), WaitUntil([State] { return State->Entered.load(); }));
		Pool->AddJob(TFunction<void()>([State]
		{
			State->Hits[1] = static_cast<int32>(FPlatformTLS::GetCurrentThreadId());
			++State->Calls;
		}));
		TestTrue(TEXT("Second job runs while the first is still blocked"), WaitUntil([State] { return State->Calls.load() == 1; }, 1.0));
		State->Release = true;
		Pool->DestroyThreads();
		TestNotEqual(TEXT("Second job was assigned to the idle worker"), State->Hits[1].load(), State->Hits[0].load());
		TestFalse(TEXT("Blocked worker did not require deadline escape"), State->TimedOut.load());
	});

	It(TEXT("TeardownJoinsActiveSliceAndReleasesQueuedWork"), [this]
	{
		const auto State = MakeShared<FWorkerState, ESPMode::ThreadSafe>();
		Pool->AddJob(TFunction<bool(double)>([State](double)
		{
			const int32 Slice = ++State->Slices;
			State->Entered = true;
			const double Deadline = FPlatformTime::Seconds() + 0.2;
			while (FPlatformTime::Seconds() < Deadline) FPlatformProcess::SleepNoStats(0.001f);
			State->Returned = true;
			return Slice >= 2;
		}));
		TestTrue(TEXT("Teardown begins with a real active slice"), WaitUntil([State] { return State->Entered.load(); }));
		TSharedPtr<int32, ESPMode::ThreadSafe> Payload = MakeShared<int32, ESPMode::ThreadSafe>(42);
		TWeakPtr<int32, ESPMode::ThreadSafe> WeakPayload = Payload;
		Pool->AddJob(TFunction<void()>([State, Payload] { ++State->Calls; }));
		Payload.Reset();
		TestTrue(TEXT("Queued function owns its payload"), WeakPayload.IsValid());
		const double Start = FPlatformTime::Seconds();
		Pool->DestroyThreads();
		TestTrue(TEXT("Cooperative teardown returns within deadline"), FPlatformTime::Seconds() - Start < 2.0);
		TestTrue(TEXT("Active slice returned before teardown finished"), State->Returned.load());
		TestEqual(TEXT("Stopped worker did not run queued function"), State->Calls.load(), 0);
		TestEqual(TEXT("Stopped worker did not execute another slice"), State->Slices.load(), 1);
		TestFalse(TEXT("Discarded queued function releases captured payload"), WeakPayload.IsValid());
		TestEqual(TEXT("Pool has no remaining workers"), Pool->ThreadPool.Num(), 0);
	});

	It(TEXT("IdleTeardownAndRecreation"), [this]
	{
		const double Start = FPlatformTime::Seconds();
		Pool->DestroyThreads();
		Pool->DestroyThreads();
		TestTrue(TEXT("Idle workers wake and repeated teardown returns promptly"), FPlatformTime::Seconds() - Start < 2.0);
		TestEqual(TEXT("No stale worker entries"), Pool->ThreadPool.Num(), 0);
		Pool->CreateThreadsForTest(1);
		const auto State = MakeShared<FWorkerState, ESPMode::ThreadSafe>();
		Pool->AddJob(TFunction<void()>([State] { ++State->Calls; }));
		TestTrue(TEXT("Recreated pool processes work"), WaitUntil([State] { return State->Calls.load() == 1; }));
		Pool->DestroyThreads();
		TestEqual(TEXT("Recreated worker executes once"), State->Calls.load(), 1);
	});
}

#endif