# Loading Screens

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** add these to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "UMG", "Slate", "SlateCore", "InputCore",
      "LimenWidgets", "LimenLevelTransitions"
  });
  ```
  The subsystem header pulls in Slate types, which `LimenLevelTransitions` only depends on privately. <!-- TODO: verify whether Slate, SlateCore and InputCore also arrive transitively through the module's public dependencies -->
- **Widget:** a Widget Blueprint whose parent is `LimenLoadingScreenWidget`, or your own C++ subclass of it (see below).
- **Data Asset:** in the Content Browser, create a **Data Asset** of class `LimenLoadingScreenParameters`, for example `DA_LoadingDefault`. Set its `LoadingScreenWidget`. Without a widget class there is no loading screen.
- **Project Settings:** under **Game > Limen - Loading Screens** set:

   Setting | Value |
   :--- | :--- |
   `LoadingScreenLiaison` | Keep the MoviePlayer default, or choose `LimenLyraLikeLoadingScreenLiaison`. |
   `DefaultLoadingScreen` | `DA_LoadingDefault` |
   `LoadingScreens` | Optional per-map overrides. |
   `bDisplayLoadingScreenInEditor` | On (the default). |

The settings class uses the `Limen` config file but does not declare `DefaultConfig`. To share the values with your team and packaged builds, make sure they are in `Config/DefaultLimen.ini`:

```ini
[/Script/LimenLevelTransitions.LimenLoadingScreenSettings]
LoadingScreenLiaison=/Script/LimenLevelTransitions.LimenMoviePlayerLoadingScreenLiaison
DefaultLoadingScreen=/Game/UI/Loading/DA_LoadingDefault.DA_LoadingDefault
```

<!-- TODO: verify where the Project Settings editor writes this class, since UCLASS(Config="Limen") has no DefaultConfig specifier -->

These are soft references held in config. Check that your cook rules include the data assets and widget.

### Choosing a Backend

 If you need | Use |
 :--- | :--- |
 A screen that keeps animating from Slate while the game thread is blocked | MoviePlayer (default) |
 Loading work that depends on `Tick`, timers or latent actions | Lyra-like |
 `PostCompleteDisplayTime`, full input blocking or waiting on streaming levels | Lyra-like |

## Minimal C++ Integration

C++ is only needed to react to progress or completion in code. Travel itself needs no extra call.

### 1. Include the Required Headers

```cpp
#include "UMG/LimenLoadingScreenWidget.h"              // custom widget base
#include "Subsystems/LimenLevelTransitionSubsystem.h"  // events and state queries
```

### 2. Core Usage

**A loading screen widget.** `MyLoadingScreenWidget.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "UMG/LimenLoadingScreenWidget.h"
#include "MyLoadingScreenWidget.generated.h"

UCLASS()
class MYGAME_API UMyLoadingScreenWidget : public ULimenLoadingScreenWidget
{
	GENERATED_BODY()

protected:
	virtual void PSOBatchingUpdated(const int32 Total, const int32 Left) override;
	virtual void LoadingCompleted() override;
};
```

`MyLoadingScreenWidget.cpp`:

```cpp
#include "MyLoadingScreenWidget.h"

void UMyLoadingScreenWidget::PSOBatchingUpdated(const int32 Total, const int32 Left)
{
	const float Progress = Total > 0 ? 1.f - static_cast<float>(Left) / Total : 1.f;
	UE_LOG(LogTemp, Log, TEXT("Loading screen PSO progress: %.0f%%"), Progress * 100.f);
}

void UMyLoadingScreenWidget::LoadingCompleted()
{
	UE_LOG(LogTemp, Log, TEXT("Loading screen: loading work completed"));
}
```

Create a Widget Blueprint from `UMyLoadingScreenWidget` and assign it to the data asset. A Blueprint-only widget can use the **On PSO Batching Updated** and **On Loading Completed** events instead.

**Observing transitions from game code.** `MyTravelSubsystem.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MyTravelSubsystem.generated.h"

UCLASS()
class MYGAME_API UMyTravelSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category="Travel")
	void TravelTo(FName LevelName);

private:
	void HandlePSOProgress(int32 Total, int32 Remaining);
	void HandleLoadingCompleted();
};
```

`MyTravelSubsystem.cpp`:

```cpp
#include "MyTravelSubsystem.h"

#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystems/LimenLevelTransitionSubsystem.h"

void UMyTravelSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// nullptr on dedicated servers, or when loading screens are disabled
	if (auto* Transitions = Collection.InitializeDependency<ULimenLevelTransitionSubsystem>())
	{
		Transitions->OnPSOProgressUpdated.AddUObject(this, &ThisClass::HandlePSOProgress);
		Transitions->OnLoadingCompleted.AddUObject(this, &ThisClass::HandleLoadingCompleted);
	}
}

void UMyTravelSubsystem::Deinitialize()
{
	if (auto* Transitions = GetGameInstance()->GetSubsystem<ULimenLevelTransitionSubsystem>())
	{
		Transitions->OnPSOProgressUpdated.RemoveAll(this);
		Transitions->OnLoadingCompleted.RemoveAll(this);
	}

	Super::Deinitialize();
}

void UMyTravelSubsystem::TravelTo(FName LevelName)
{
	// The loading screen reacts to the map load
	UGameplayStatics::OpenLevel(GetGameInstance(), LevelName);
}

void UMyTravelSubsystem::HandlePSOProgress(int32 Total, int32 Remaining)
{
	UE_LOG(LogTemp, Log, TEXT("PSOs remaining: %d of %d"), Remaining, Total);
}

void UMyTravelSubsystem::HandleLoadingCompleted()
{
	UE_LOG(LogTemp, Log, TEXT("Level transition work completed"));
}
```

## Verification

1. Run as **Standalone Game** or a packaged build. With the default backend, Play In Editor is not expected to show the screen.
2. Call `TravelTo` with another map.
3. With the default `Timed` behaviour, the widget should stay for about `MinimumDisplayTime` (3 seconds) or until loading work ends, whichever is later.
4. The log should show `Level transition work completed` once per load.

PSO progress lines appear only in non-editor builds that have PSOs to precompile.

The module's `LimenIntegration.Rendered.Core.LevelTransitions.TransientLoadingScreenPresentation` automation test checks the MoviePlayer path during real travel without any project assets.

## Common Pitfalls

* **Expecting it in PIE.** The default MoviePlayer backend needs the MoviePlayer to be enabled. `-NoMoviePlayer` and `-nullrhi` runs are unsuitable too.
* **Null subsystem.** Always check the result of `GetSubsystem`.
* **Completion is not "screen closed".** `OnLoadingCompleted` fires while the screen is still visible, including for `Persistent` screens.
* **Persistent screens** need a dismiss input after the work is done. Tell the player which key to press.
* **`PostCompleteDisplayTime` has no effect** with the default MoviePlayer backend.
* **Gameplay under the screen.** The MoviePlayer backend does not tick the engine. The Lyra-like backend does, so the new world is already running behind the screen.
* **Input with MoviePlayer.** Do not rely on it to block input; it only consumes dismiss presses.
* **Seamless travel** is not expected to show a screen.

## Next Steps

* [Architecture: Loading Screens](limen-level-transitions-system-loading-screen.md)
* [`ULimenLevelTransitionSubsystem` API Reference](limen-level-transitions-api-ulimen-level-transition-subsystem.md)
* [Quick Start: Async Initialization](limen-level-transitions-quickstart-async-initialization.md)
