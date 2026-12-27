# Job Scheduling

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenThreadPool"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your module's `.Build.cs`. The example also uses `Core`, `CoreUObject` and `Engine` types, which game modules normally list already:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenThreadPool" });
  ```
- **Required Setup:** Enable the pool, which is off by default. Add this to `Config/DefaultLimen.ini`:
  ```ini
  [/Script/LimenThreadPool.LimenThreadPoolDeveloperSettings]
  bUseSubsystem=True
  bAutoDetermineThreadCount=True
  MemoryPerThreadInBytes=131072
  ThreadsPriority=Normal
  ```
  On platforms other than Windows, automatic sizing returns zero. Set `bAutoDetermineThreadCount=False` and `NumThreadsToUse` to a positive number instead.

  `MemoryPerThreadInBytes` is set explicitly because the built-in default is only 512 bytes.

The same options are shown under **Project Settings > Game > Limen - Thread Pool**. Check that your changes reach `Config/DefaultLimen.ini`: the settings class has no `defaultconfig` specifier. <!-- TODO: verify where the Project Settings panel saves these values; without defaultconfig it may write to the local Saved/Config folder -->

The machine also needs at least two logical cores.

## Minimal C++ Integration

The actor below submits the three kinds of job and receives each result on the game thread.

### 1. Include the Required Headers
```cpp
#include "Subsystems/LimenThreadPoolSubsystem.h"
```

### 2. Declare the Actor

`ThreadPoolExampleActor.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ThreadPoolExampleActor.generated.h"

UCLASS()
class AThreadPoolExampleActor : public AActor
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;

private:
	void HandleSumReady(const TCHAR* Source, int64 Sum);
};
```

### 3. Core Usage

`ThreadPoolExampleActor.cpp`:

```cpp
#include "ThreadPoolExampleActor.h"

#include "Async/Async.h"
#include "Engine/GameInstance.h"
#include "Subsystems/LimenThreadPoolSubsystem.h"

namespace
{
	/** Adds the numbers 1..Limit, yielding whenever the slice budget runs out. */
	class FSlicedSumJob final : public ULimenThreadPoolSubsystem::ISliceJob
	{
	public:
		FSlicedSumJob(const int64 InLimit, TFunction<void(int64)> InOnDone)
			: Limit(InLimit), OnDone(MoveTemp(InOnDone))
		{
		}

		virtual bool ExecuteSlice(const double BudgetSeconds) override
		{
			const FBudgetHelper Budget(BudgetSeconds);

			while (Next <= Limit)
			{
				Sum += Next++;

				// Members keep the progress, so the next slice resumes here.
				if (Next % 1024 == 0 && Budget.ShouldYield())
				{
					return false;
				}
			}

			AsyncTask(ENamedThreads::GameThread, [Callback = MoveTemp(OnDone), Result = Sum]
			{
				Callback(Result);
			});
			return true;
		}

	private:
		int64 Limit;
		int64 Next = 1;
		int64 Sum = 0;
		TFunction<void(int64)> OnDone;
	};
}

void AThreadPoolExampleActor::BeginPlay()
{
	Super::BeginPlay();

	const UGameInstance* GameInstance = GetGameInstance();
	ULimenThreadPoolSubsystem* Pool = GameInstance ? GameInstance->GetSubsystem<ULimenThreadPoolSubsystem>() : nullptr;
	if (!Pool)
	{
		UE_LOG(LogTemp, Warning, TEXT("Thread pool is not available."));
		return;
	}

	const TWeakObjectPtr<AThreadPoolExampleActor> WeakThis(this);

	// 1. One-shot job.
	Pool->AddJob(TFunction<void()>([WeakThis]
	{
		int64 Sum = 0;
		for (int64 Value = 1; Value <= 1000000; ++Value)
		{
			Sum += Value;
		}

		AsyncTask(ENamedThreads::GameThread, [WeakThis, Sum]
		{
			if (AThreadPoolExampleActor* Self = WeakThis.Get())
			{
				Self->HandleSumReady(TEXT("One-shot"), Sum);
			}
		});
	}));

	// 2. Resumable callable: return false to be called again.
	Pool->AddJob(TFunction<bool(double)>(
		[WeakThis, Next = int64(1), Sum = int64(0)](const double BudgetSeconds) mutable
		{
			const ULimenThreadPoolSubsystem::ISliceJob::FBudgetHelper Budget(BudgetSeconds);

			while (Next <= 1000000)
			{
				Sum += Next++;
				if (Next % 1024 == 0 && Budget.ShouldYield())
				{
					return false;
				}
			}

			AsyncTask(ENamedThreads::GameThread, [WeakThis, Result = Sum]
			{
				if (AThreadPoolExampleActor* Self = WeakThis.Get())
				{
					Self->HandleSumReady(TEXT("Resumable"), Result);
				}
			});
			return true;
		}));

	// 3. Custom job object.
	const TSharedRef<FSlicedSumJob> Job = MakeShared<FSlicedSumJob>(100000000, [WeakThis](const int64 Sum)
	{
		if (AThreadPoolExampleActor* Self = WeakThis.Get())
		{
			Self->HandleSumReady(TEXT("Custom"), Sum);
		}
	});
	Pool->AddJob(StaticCastSharedRef<ULimenThreadPoolSubsystem::ISliceJob>(Job));
}

void AThreadPoolExampleActor::HandleSumReady(const TCHAR* Source, const int64 Sum)
{
	check(IsInGameThread());
	UE_LOG(LogTemp, Display, TEXT("%s job finished. Sum = %lld"), Source, Sum);
}
```

Wrapping lambdas in `TFunction<void()>` or `TFunction<bool(double)>` makes the chosen `AddJob` overload explicit.

## Verification

Place the actor in a level and start Play. In the Output Log you should see:

* A `LogLimen` message reporting how many threads were created.
* A `LogLimen` message for each queued job, naming the worker.
* Outside Shipping and Test builds, a `LogLimen` message for each completed job.
* Three `LogTemp` results, in no guaranteed order:

```text
One-shot job finished. Sum = 500000500000
Resumable job finished. Sum = 500000500000
Custom job finished. Sum = 5000000050000000
```

If you see `Thread pool is not available.` instead, look for the earlier `LogLimen` message that says why the subsystem was skipped. It is logged at `Log` verbosity, not as a warning.

## Common Pitfalls

* **Forgetting to enable the pool:** `bUseSubsystem` is `false` by default. Always check the subsystem pointer.
* **Submitting from a worker:** `AddJob` asserts outside the game thread.
* **Touching `UObject`s in a job:** capture a `TWeakObjectPtr` and call `Get()` only inside a game-thread task. Do not capture raw `this`.
* **Expecting completion on shutdown:** queued jobs and unfinished sliced jobs are dropped without any callback when the game instance shuts down.
* **Long one-shot jobs:** they delay everything queued on the same worker and block shutdown until they return. Workers are chosen by job count, not job cost, so a new job can still be assigned behind a long one. Slice long work.
* **Returning `false` to wait:** the job is re-run immediately when nothing else is queued, which keeps a core busy.
* **Yielding without progress:** do some work before checking `ShouldYield()`, and keep all progress in members or captures.
* **Move-only captures:** `TFunction` must be copyable, so a lambda cannot capture a `TUniquePtr`. Keep such state in an `ISliceJob` member.

## Next Steps
* [Architecture: Job Scheduling](limen-thread-pool-system-job-scheduling.md)
* [`ULimenThreadPoolSubsystem` API Reference](limen-thread-pool-api-ulimen-thread-pool-subsystem.md)
