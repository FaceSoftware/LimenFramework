# Cinematic View Target

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCinematics"` and the modules whose types you use directly to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine",
      "LimenCore", "LimenCinematics"
  });
  ```

No Gameplay Tags, Project Settings, or INI entries are required.

## Minimal C++ Integration

`ALimenCinematicActor` is abstract, so create a subclass. This one blends in, holds the view for a set time, and blends back.

### 1. Declare the Subclass

```cpp
// MyCinematicCamera.h
#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenCinematicActor.h"
#include "MyCinematicCamera.generated.h"

UCLASS()
class MYGAME_API AMyCinematicCamera : public ALimenCinematicActor
{
	GENERATED_BODY()

public:
	AMyCinematicCamera();

	UFUNCTION(BlueprintCallable, Category = "Cinematic")
	void PlayFor(APlayerController* PlayerController, float Duration);

protected:
	virtual void OnViewTargetSetToSelf() override;
	virtual void OnViewTargetRestored() override;

private:
	FTimerHandle HoldTimerHandle;
	float HoldDuration = 3.f;
};
```

### 2. Core Usage

```cpp
// MyCinematicCamera.cpp
#include "MyCinematicCamera.h"

#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

AMyCinematicCamera::AMyCinematicCamera()
{
	ViewTargetInTransitionParams.BlendTime = 0.5f;
	ViewTargetOutTransitionParams.BlendTime = 0.5f;
}

void AMyCinematicCamera::PlayFor(APlayerController* PlayerController, const float Duration)
{
	if (IsCinematicPlaying()) return;

	HoldDuration = FMath::Max(Duration, UE_KINDA_SMALL_NUMBER);
	StartCinematic(PlayerController);
}

void AMyCinematicCamera::OnViewTargetSetToSelf()
{
	Super::OnViewTargetSetToSelf(); // Disables pawn input.

	GetWorldTimerManager().SetTimer(HoldTimerHandle, this, &ThisClass::StopCinematic, HoldDuration, false);
}

void AMyCinematicCamera::OnViewTargetRestored()
{
	GetWorldTimerManager().ClearTimer(HoldTimerHandle);

	Super::OnViewTargetRestored(); // Restores pawn input and cinematic mode.
}
```

### 3. Trigger It

```cpp
// CinematicCamera is an AMyCinematicCamera* placed in the level.
CinematicCamera->PlayFor(GetWorld()->GetFirstPlayerController(), 4.f);
```

`GetFirstPlayerController()` is suitable for single player. In multiplayer, pass the local controller of the player who should see the cinematic.

## Verification

1. Place a `MyCinematicCamera` (or a Blueprint child of it) and aim its `MainCamera` component.
2. Play in editor and call `PlayFor`.
3. The view blends to the camera, move and look input are ignored, and the Blueprint event `CinematicStart` fires once the blend completes.
4. After the hold time the view blends back and control returns. `IsCinematicPlaying()` returns `false` only after the exit blend ends.

The automation test `Limen.Core.Cinematics.InputRestorationAndCancellation` covers the restore paths.

## Common Pitfalls

- **Forgetting `Super`** in `OnViewTargetRestored()` leaves the player without input and keeps stale saved state.
- **Expecting `CinematicStart` immediately.** It fires after the entry blend, and never fires if you stop during that blend.
- **Restarting too early.** `StartCinematic` is ignored while the exit blend is running.
- **Post-process override.** Set `bOverrideCamerasPostProcessSettings` before `BeginPlay` (in the editor, the constructor, or between `SpawnActorDeferred` and `FinishSpawning`). With the flag set, `SetPostProcessSettings()` also updates the cameras at runtime.
- **Overlapping cinematics.** Stop the active cinematic actor before starting another for the same player.

## Next Steps

* [Architecture: Cinematic View Target](limen-cinematics-system-cinematic-view-target.md)
* [`ALimenCinematicActor` API Reference](limen-cinematics-api-a-limen-cinematic-actor.md)
* [Module Overview](limen-cinematics-overview.md)
