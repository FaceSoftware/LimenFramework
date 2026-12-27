# Async Initialization

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:**
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenLevelTransitions" });
  ```
- **Required Setup:** a working loading screen. Follow [Quick Start: Loading Screens](limen-level-transitions-quickstart-loading-screen.md) first; without one, nothing calls `IsWorking()`.

## Minimal C++ Integration

This actor does its startup work on the thread pool. It works with both backends because finishing does not depend on the engine ticking.

### 1. Include the Required Headers

```cpp
#include "Interface/LimenAsyncInitializer.h"
```

### 2. Core Usage

**Declare the initializer.** `MyWarmupActor.h`:

```cpp
#pragma once

#include <atomic>

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interface/LimenAsyncInitializer.h"
#include "MyWarmupActor.generated.h"

UCLASS()
class MYGAME_API AMyWarmupActor : public AActor, public ILimenAsyncInitializer
{
	GENERATED_BODY()

public:
	virtual bool IsWorking_Implementation() const override;

protected:
	virtual void BeginPlay() override;

private:
	// Shared with the worker so the task stays safe if the actor is destroyed first
	TSharedRef<std::atomic<bool>> bWorking = MakeShared<std::atomic<bool>>(false);
};
```

**Start the work and report it.** `MyWarmupActor.cpp`:

```cpp
#include "MyWarmupActor.h"

#include "Async/Async.h"
#include "HAL/PlatformProcess.h"

void AMyWarmupActor::BeginPlay()
{
	Super::BeginPlay();

	bWorking->store(true);

	Async(EAsyncExecution::ThreadPool, [Flag = bWorking]
	{
		// Replace with your own thread-safe work; do not touch UObjects here
		FPlatformProcess::Sleep(5.f);

		Flag->store(false);
		UE_LOG(LogTemp, Log, TEXT("Warmup finished"));
	});
}

bool AMyWarmupActor::IsWorking_Implementation() const
{
	return bWorking->load();
}
```

**Place it in the map.** Put `AMyWarmupActor` in the destination level. No registration is needed. The same pattern works on a `UActorComponent` that implements `ILimenAsyncInitializer`, as long as the component is registered.

## Verification

1. Run as **Standalone Game** or a packaged build.
2. Travel to the map containing the actor.
3. The loading screen should stay until after `Warmup finished` is logged, even though the default minimum time is 3 seconds.
4. `OnLoadingCompleted` fires after the warmup.

The module's `Limen.Core.LevelTransitions.ZeroMultipleAndLateInitializers` automation test covers the gating logic with several actors, late joiners and components.

## Common Pitfalls

* **Using a timer or Tick to finish.** With the default MoviePlayer backend this leaves the loading screen up forever.
* **Never clearing the flag.** There is no timeout. Clear it on failure paths too.
* **Starting work too late.** Set the flag no later than `BeginPlay`. With the MoviePlayer backend, work that starts after completion is ignored. With the Lyra-like backend it holds the screen again, but `OnLoadingCompleted` has already fired.
* **Implementing it on a subsystem or plain `UObject`.** It is never polled. Wrap it in an actor or component.
* **Unregistered components** are skipped.
* **Slow `IsWorking()`.** It is polled repeatedly; only read a flag.

## Next Steps

* [Architecture: Async Initialization](limen-level-transitions-system-async-initialization.md)
* [`ILimenAsyncInitializer` API Reference](limen-level-transitions-api-ilimen-async-initializer.md)
* [Architecture: Loading Screens](limen-level-transitions-system-loading-screen.md)
