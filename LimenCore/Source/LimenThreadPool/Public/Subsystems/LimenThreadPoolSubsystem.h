// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Containers/MpscQueue.h"
#include "HAL/Event.h"
#include "HAL/Runnable.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LimenThreadPoolSubsystem.generated.h"


class FEventRef;

/** Game-instance subsystem that schedules work across a pool of worker threads. */
UCLASS()
class LIMENTHREADPOOL_API ULimenThreadPoolSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

	friend class FThreadPoolSpec;
	friend class FThreadPoolBoundarySpec;
	friend class FLimenThreadPoolThroughputTest;
	friend class FLimenThreadPoolChurnTest;

public:
	/** Interface for jobs that may be resumed over multiple worker slices. */
	struct ISliceJob
	{
		/** Allows implementations to be destroyed through the job interface. */
		virtual ~ISliceJob() = default;

		/** Performs a bounded unit of work; returns true when the job is complete. */
		virtual bool ExecuteSlice(double BudgetSeconds) = 0;

		/** Helper that tracks whether a job's slice budget has elapsed. */
		struct FBudgetHelper
		{
			/** Starts a budget timer for the given duration in seconds. */
			explicit FBudgetHelper(const double BudgetSeconds)
			{
				Start = FPlatformTime::Cycles64();
				Budget = FPlatformTime::SecondsToCycles64(BudgetSeconds);
			}

			/** Reports whether the allotted execution budget has elapsed. */
			bool ShouldYield() const
			{
				return FPlatformTime::Cycles64() - Start >= Budget;
			}

 	private:
		/** Cycle counter captured when the budget helper is created. */
			uint64 Start;
			/** Slice budget converted to platform cycles. */
			uint64 Budget;
		};
	};

private:
	/** Adapter that wraps a callable returning whether its work is complete. */
	struct FDummySliceJob final : ISliceJob
	{
		/** Wraps a slice callback as a thread-pool job. */
		explicit FDummySliceJob(const TFunction<bool(double)>& InJob) : Job(InJob)
		{
			
		}
		/** Executes one callback slice and returns its completion state. */
		virtual bool ExecuteSlice(const double BudgetSeconds) override
		{
			check(Job)
			return Job(BudgetSeconds);
		}

	private:
		/** Callable executed on each slice. */
		TFunction<bool(double)> Job;
	};
	/** Adapter that executes a non-sliced callable exactly once. */
	struct FUnslicedJob final : ISliceJob
	{
		/** Wraps a callable that completes in a single execution. */
		explicit FUnslicedJob(const TFunction<void()>& InJob) : Job(InJob)
		{
			
		}
		/** Executes the callable once and reports completion. */
		virtual bool ExecuteSlice(const double BudgetSeconds) override
		{
			check(Job)
			Job();
			return true;
		}

	private:
		/** Callable executed by the worker. */
		TFunction<void()> Job;
	};
	/** Runnable worker that drains and reschedules its own job queue. */
	class FPoolWorker final : public FRunnable
	{ 		
	public:
		/** Diagnostic name assigned to this worker thread. */
		FString ThreadName;
		
		/** Creates a worker with an empty job queue. */
		FPoolWorker();
		/** Stops the worker and releases its synchronization resources. */
		virtual ~FPoolWorker() override;
		/** Performs worker shutdown cleanup. */
		virtual void Exit() override;
		/** Initializes the worker thread. */
		virtual bool Init() override;
		/** Runs the worker's job-processing loop. */
		virtual uint32 Run() override;
		/** Requests that the worker stop processing jobs. */
		virtual void Stop() override;

		/** Adds a sliceable job to this worker's queue. */
		void QueueJob(const TSharedRef<ISliceJob>& NewJob);

		/** Returns the number of queued jobs. */
		int32 GetQueuedJobsCount() const;
		/** Wakes the worker from its queue wait. */
		void DiscardWaitEvent() const;
		
	private:
		/** Signals that the worker should exit its processing loop. */
		std::atomic<bool> bShouldStop;
		/** Event used to wake the worker when work is queued or shutdown begins. */
		FSharedEventRef QueueCondition;
		/** Jobs awaiting execution by this worker. */
		TMpscQueue<TSharedPtr<ISliceJob>> QueuedJobs;
		/** Number of queued jobs, including any active sliced job. */
		std::atomic_int32_t QueuedJobsCount;
		/** Maximum time budget allocated to each execution slice. */
		const double SliceBudget = 1.f / 16.f; // 16 frame times
	};

public:
	/** Creates the subsystem with default worker configuration. */
	ULimenThreadPoolSubsystem();
	/** Determines whether this subsystem should exist for the given outer. */
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	/** Initializes the worker pool. */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	/** Stops workers and releases pool state. */
	virtual void Deinitialize() override;

	/** Queues a non-sliced task for execution. */
	void AddJob(const TFunction<void()>& Job);
	/** Queues a task that may yield and resume across slices. */
	void AddJob(const TFunction<bool(double)>& Job);
	/** Queues an explicitly implemented sliceable job. */
	void AddJob(const TSharedRef<ISliceJob>& Job);

protected:
	/** Creates workers using the configured thread count. */
	void CreateThreads();
	/** Stops and joins all workers, then clears the pool. */
	void DestroyThreads();
	/** Selects the worker with the fewest queued jobs. */
	TSharedRef<FPoolWorker, ESPMode::NotThreadSafe> GetAvailableThread() const;

private:
	/** Worker-to-thread mapping for all live pool workers. */
	TMap<TSharedRef<FPoolWorker, ESPMode::NotThreadSafe>, TSharedRef<FRunnableThread, ESPMode::NotThreadSafe>> ThreadPool;
	/** Number of workers requested for normal subsystem startup. */
	int32 ThreadCount;

	/** Creates the requested worker count for automation tests. */
	void CreateThreadsForTest(const int32 NumberOfThreads);
};
