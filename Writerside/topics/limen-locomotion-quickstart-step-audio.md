# Step Audio

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine",
      "LimenCore", "LimenLocomotion"
  });
  ```
- **Required Setup:**
  - A pawn with a `UPawnMovementComponent`, such as any `ACharacter`.
  - One physical material per surface type, assigned to your ground materials or meshes.
  - One `ULimenCharacterMovementAudioData` data asset per physical material, with `PhysicalMaterial` and `StepsAudio` set, and optionally `Attenuation`.

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Components/LimenStepAudioComponent.h"
```

### 2. Core Usage

`MyCharacter.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyCharacter.generated.h"


class ULimenStepAudioComponent;

UCLASS()
class AMyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMyCharacter();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Audio")
	TObjectPtr<ULimenStepAudioComponent> StepAudio;
};
```

`MyCharacter.cpp`

```cpp
#include "MyCharacter.h"

#include "Components/LimenStepAudioComponent.h"


AMyCharacter::AMyCharacter()
{
	StepAudio = CreateDefaultSubobject<ULimenStepAudioComponent>(TEXT("StepAudio"));
	StepAudio->SetupAttachment(GetRootComponent());
}
```

No further calls are needed. The component starts working at `BeginPlay`.

### 3. Configure the Blueprint Defaults

Create a Blueprint subclass of `AMyCharacter`, select `StepAudio` and set:

 Property | Example |
 :--- | :--- |
 `SoundSettingsList` | Your step audio data assets. |
 `StepsSoundDelayBySpeed` | `100` → `(0.65, 0.4)`, `400` → `(0.45, 0.8)`, `800` → `(0.3, 1.0)` |
 `MinimumSilentSpeed` | A value above your walk speed, such as `601` for the default `ACharacter` walk speed of `600`. |
 `LineTraceCollisionChannel` | A channel that your ground blocks. |
 `bPlayIn3DSpace` | `true`. Set `false` to play without spatialization. |
 Attenuation settings (inherited from `UAudioComponent`) | Optional fallback for data assets without an `Attenuation`. Leave **Override Attenuation** off. |

In each map entry, `X` is the delay in seconds and `Y` is the volume multiplier.

### 4. Let AI Hear the Steps

Give the listening AI controller an `AIPerceptionComponent` with a hearing sense, and enable the affiliation flags that cover your player. The noise range is the falloff distance of the surface's data asset `Attenuation`, and is `1000` when there is none.

## Verification
- Walk across two surfaces and confirm that each plays its own sound.
- Hold a constant speed and confirm that the steps continue.
- Speed up and slow down and confirm that the cadence and volume follow.
- Press the apostrophe key (`'`) in Play-In-Editor to open the gameplay debugger, and confirm the AI registers hearing stimuli when you move faster than `MinimumSilentSpeed`.

## Common Pitfalls
- **Silent with an empty speed map.** `StepsSoundDelayBySpeed` has no default entries.
- **Silent on a surface.** The material has no data asset in `SoundSettingsList`, or the ground does not block the trace channel.
- **Data asset attenuation ignored.** **Override Attenuation** on the component takes precedence over it.
- **Crash on a surface lookup.** A `SoundSettingsList` entry that points to a missing asset is not checked. Fix or remove broken references.
- **Doubled footsteps.** Calling `PlayStepAudio` from animation notifies adds to the timer-driven steps.
- **Adding the movement component at runtime.** It is only looked up in `BeginPlay`.

## Next Steps
* [Architecture: Step Audio](limen-locomotion-system-step-audio.md)
* [`ULimenStepAudioComponent` API Reference](limen-locomotion-api-ulimen-step-audio-component.md)
* [Camera Shake](limen-locomotion-quickstart-camera-shake.md)
* [Module Overview](limen-locomotion-overview.md)
