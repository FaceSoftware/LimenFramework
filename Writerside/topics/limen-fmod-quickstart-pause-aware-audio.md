# Pause-Aware Audio

## Prerequisites
- **Plugin:** `LimenFMOD` enabled in your `.uproject` or `.uplugin`. It depends on the `FMODStudio` and `LimenCore` plugins.
- **Module Dependency:** Add the following to your target module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "FMODStudio", "LimenFMOD" });
  ```
- **Required Setup:**
  - Your game mode derives from [`ALimenGameModeBase`](limen-game-framework-api-limen-game-mode-base.md).
  - FMOD Studio is configured for the project, and the banks containing your events are loaded.

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Components/LimenFMODAudioComponent.h"
#include "FMODEvent.h"
```

### 2. Core Usage

`MachineActor.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MachineActor.generated.h"

class UFMODEvent;
class ULimenFMODAudioComponent;

UCLASS()
class AMachineActor : public AActor
{
	GENERATED_BODY()

public:
	AMachineActor();
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category="Audio")
	TObjectPtr<ULimenFMODAudioComponent> MachineAudio;

	UPROPERTY(EditDefaultsOnly, Category="Audio")
	TObjectPtr<UFMODEvent> MachineLoop;
};
```

`MachineActor.cpp`:

```cpp
#include "MachineActor.h"

#include "Components/LimenFMODAudioComponent.h"
#include "FMODEvent.h"

AMachineActor::AMachineActor()
{
	MachineAudio = CreateDefaultSubobject<ULimenFMODAudioComponent>(TEXT("MachineAudio"));
	RootComponent = MachineAudio;
}

void AMachineActor::BeginPlay()
{
	// Component BeginPlay runs here and binds to the game mode's pause delegate.
	Super::BeginPlay();

	MachineAudio->SetEvent(MachineLoop);
	// Auto-activation is off, so start playback explicitly.
	MachineAudio->Play();
}
```

To keep one component playing through a pause:

```cpp
MachineAudio->SetPausePlaybackWithWorld(false);
```

### 3. Without code

Place a **LimenFMODAmbientSound** actor in the level and assign an FMOD event to its audio component. Check the component's **Auto Activate** setting, or call `Play` from Blueprint.

<!-- TODO: verify the effective Auto Activate value on ALimenFMODAmbientSound; the Limen component sets it to false, but the FMOD base actor may override it -->

## Verification

1. Assign a looping event and start play as standalone or listen server.
2. Call `UGameplayStatics::SetGamePaused(this, true)`. The sound should pause.
3. Call `UGameplayStatics::SetGamePaused(this, false)`. It should continue from the same position.

The module writes no log messages for this system.

## Common Pitfalls

* **Game mode not derived from `ALimenGameModeBase`:** the sound plays but never pauses, with no warning.
* **Network clients:** the binding is made only where the authoritative game mode exists. Handle client-side pausing yourself if you need it.
* **Starting a sound while paused:** the component does not read the current pause state.
* **Overriding `BeginPlay` or `EndPlay` in a subclass without calling `Super`:** this loses the binding or leaves it in place.
* **Turning pause following off while paused:** the sound stays paused until you call `SetPaused(false)`.

## Next Steps
* [Architecture: Pause-Aware Audio](limen-fmod-system-pause-aware-audio.md)
* [Footstep Audio](limen-fmod-quickstart-footstep-audio.md)
* [Module Overview](limen-fmod-module-overview.md)
