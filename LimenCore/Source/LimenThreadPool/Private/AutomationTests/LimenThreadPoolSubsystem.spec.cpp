#include "Async/Async.h"
#include "LogMacros/LimenLogMacros.h"
#include "Misc/AutomationTest.h"
#include "Subsystems/LimenThreadPoolSubsystem.h"


BEGIN_DEFINE_SPEC(FThreadPoolSpec, "Limen.Core.ThreadPool.PrimeWorkload",
				  EAutomationTestFlags_ApplicationContextMask |
				  EAutomationTestFlags::HighPriority | EAutomationTestFlags::EngineFilter)


/** Incrementally tests a candidate number for primality within slice budgets. */
class FPrimeCheckTest final : public ULimenThreadPoolSubsystem::ISliceJob
{
public:
	/** Callback invoked when this candidate has been fully checked. */
	FSimpleDelegate OnThreadDone;

	/** Creates a prime-check job for the supplied candidate number. */
	explicit FPrimeCheckTest(uint64 InNumber)
		: N(InNumber)
	{
		// Trivial cases handled on first ExecuteSlice
	}

	/** Performs a bounded portion of the primality check and reports completion. */
	virtual bool ExecuteSlice(const double BudgetSeconds) override
	{
		if (bFinished)
		{
			OnThreadDone.Execute();
			return true;
		}

		const FBudgetHelper Helper(BudgetSeconds);

		// First-time initialization and trivial checks
		if (!bInitialized)
		{
			if (N < 2)
			{
				bIsPrime = false; bFinished = true;
				OnThreadDone.Execute();
				return true;
			}
			if ((N & 1ull) == 0ull)
			{
				bIsPrime = (N == 2ull); bFinished = true;
				OnThreadDone.Execute();
				return true;
			}
			NextDivisor = 3;                 // start at first odd divisor
			bInitialized = true;
		}

		// Test odd divisors; use N/NextDivisor to avoid i*i overflow
		for (; (uint64)NextDivisor <= N / (uint64)NextDivisor; NextDivisor += 2)
		{
			if ((N % (uint64)NextDivisor) == 0ull)
			{
				bIsPrime = false; bFinished = true;
				OnThreadDone.Execute();
				return true;
			}

			if (Helper.ShouldYield())
			{
				Slices++;
				return false; // yield — state (NextDivisor) is preserved
			}
		}

		// If we got here, no divisors found
		bIsPrime = true;
		bFinished = true;
		OnThreadDone.Execute();
		return true;
	}

	/** Returns whether the candidate has completed processing. */
	bool IsFinished() const { return bFinished; }
	/** Returns the primality result once available. */
	bool GetResult() const  { return bIsPrime; }
	/** Returns the candidate number being checked. */
	uint64 GetNumber() const { return N; }
	/** Returns the next divisor to test. */
	int32 GetProgressDivisor() const { return NextDivisor; }
	/** Returns the number of slices that yielded before completion. */
	int32 GetSlicesExecuted() const { return Slices; }

private:
	/** Candidate number whose primality is being tested. */
	uint64 N = 0;
	/** Odd divisor at which the next slice resumes. */
	int32  NextDivisor = 3;   // resumes here on next slice
	/** Whether candidate validation has initialized. */
	bool   bInitialized = false;
	/** Whether the primality check has completed. */
	bool   bFinished    = false;
	/** Whether the candidate is prime after completion. */
	bool   bIsPrime     = false;
	/** Number of times the job yielded to a later slice. */
	int32 Slices = 0;
};

/** Independent reference primality check used to validate the sliced job. */
FORCEINLINE static bool IsPrime64(const uint64 N)
{
	if (N < 2) return false;
	if ((N & 1ull) == 0ull) return N == 2;
	if (N % 3ull == 0ull)   return N == 3;

	// check 6k ± 1
	for (uint64 i = 5; i <= N / i; i += 6)
	{
		if (N % i == 0ull || N % (i + 2) == 0ull) return false;
	}
	return true;
}

/** Returns the next prime greater than or equal to the supplied value. */
FORCEINLINE static uint64 NextPrime64(uint64 n)
{
	if (n <= 2) return 2;
	if ((n & 1ull) == 0ull) ++n;            // make odd
	while (!IsPrime64(n)) n += 2;           // skip evens
	return n;
}

/** Number of completed jobs observed by the spec. */
std::atomic<int32> CompletedJobs;
/** Number of prime-check jobs submitted for the current spec run. */
int32 NumberOfJobs;
/** Thread-pool subsystem used by the current spec run. */
ULimenThreadPoolSubsystem* ThreadPoolSubsystem = nullptr;
/** Prime-check jobs retained until the run's completion assertions. */
TArray<TSharedPtr<FPrimeCheckTest>> Jobs;

END_DEFINE_SPEC(FThreadPoolSpec)


void FThreadPoolSpec::Define()
{
	Describe(TEXT("When work is queued into the thread pool"), [this]
	{
		BeforeEach([this]
		{
			CompletedJobs = 0;
			Jobs.Empty();
#if PLATFORM_WINDOWS
			NumberOfJobs = FWindowsPlatformMisc::NumberOfCores();
#else
			NumberOfJobs = FGenericPlatformMisc::NumberOfCores();
#endif
			NumberOfJobs *= 5;
			ThreadPoolSubsystem = NewObject<ULimenThreadPoolSubsystem>(GetTransientOuterForRename(ULimenThreadPoolSubsystem::StaticClass()));
			ThreadPoolSubsystem->AddToRoot();
			ThreadPoolSubsystem->CreateThreadsForTest(FGenericPlatformMisc::NumberOfCores());
		});
		
		LatentIt(TEXT("should confirm the work is completed successfully"), [this] (const FDoneDelegate& DoneDelegate)
		{
			TArray<uint64> PrimeList;
			PrimeList.Push(1000003);
			PrimeList.Push(1000033);
			PrimeList.Push(1000037);
			PrimeList.Push(1000039);

			auto OnJobDone = [this, DoneDelegate]
			{
				if (++CompletedJobs != NumberOfJobs) return;

				// ensure we run on GT (if not already)
				AsyncTask(ENamedThreads::GameThread, [this, DoneDelegate]
				{
					TestTrue(TEXT("Completion runs on game thread"), IsInGameThread());
					TestEqual(TEXT("All jobs completed exactly once"), CompletedJobs.load(), NumberOfJobs);
					for (const auto& Job : Jobs)
					{
						TestTrue(TEXT("Prime job finished before completion"), Job->IsFinished());
						TestEqual(TEXT("Prime result matches independent calculation"), Job->GetResult(), IsPrime64(Job->GetNumber()));
					}
					DoneDelegate.ExecuteIfBound();
				});
			};

			int32 PrimeIndex = 0;
			for (int32 i = 0; i < NumberOfJobs; ++i)
			{
				if (!PrimeList.IsValidIndex(PrimeIndex)) {PrimeIndex = 0; }

				TSharedRef<FPrimeCheckTest> Temp = MakeShared<FPrimeCheckTest>(PrimeList[PrimeIndex]);
				Temp->OnThreadDone.BindLambda(OnJobDone);
				Jobs.Push(Temp);
				++PrimeIndex;
			}

			for (const TSharedPtr<FPrimeCheckTest>& Job : Jobs)
			{
				ThreadPoolSubsystem->AddJob(StaticCastSharedRef<ULimenThreadPoolSubsystem::ISliceJob>(Job.ToSharedRef()));
			}
		});

		AfterEach([this]
		{
			int32 JobNumber = 1;
			for (const auto& Job : Jobs)
			{
				STATIC_LIMEN_LOG(LogLimenCore, Log, FString(TEXT("FThreadPoolSpec")), TEXT("Job %d executed %d slices!"), JobNumber, Job->GetSlicesExecuted());
				JobNumber++;
			}
			Jobs.Empty();
			
			if (ThreadPoolSubsystem)
			{
				ThreadPoolSubsystem->DestroyThreads();
				ThreadPoolSubsystem->RemoveFromRoot();
				ThreadPoolSubsystem->MarkAsGarbage();
				ThreadPoolSubsystem = nullptr;
			}
		});
	});
}
