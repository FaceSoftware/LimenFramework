# Camera Shake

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
- **Required Setup:** A looping or infinite-duration `UCameraShakeBase` Blueprint asset, and a pawn with a `UPawnMovementComponent`.

## Minimal C++ Integration

The component is added to a character and reactivated on possession changes.

### 1. Include the Required Headers
```cpp
#include "Components/LimenCameraShakeComponent.h"
```

### 2. Core Usage

`MyCharacter.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyCharacter.generated.h"


class ULimenCameraShakeComponent;

UCLASS()
class AMyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMyCharacter();
	virtual void NotifyControllerChanged() override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
	TObjectPtr<ULimenCameraShakeComponent> MovementShake;
};
```

`MyCharacter.cpp`

```cpp
#include "MyCharacter.h"

#include "Components/LimenCameraShakeComponent.h"


AMyCharacter::AMyCharacter()
{
	MovementShake = CreateDefaultSubobject<ULimenCameraShakeComponent>(TEXT("MovementShake"));
	MovementShake->SetupAttachment(GetRootComponent());
}

void AMyCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	// The controller can arrive after the component's BeginPlay, so start the shake again.
	// Activate itself ignores AI controllers.
	if (IsLocallyControlled())
	{
		MovementShake->Activate(true);
	}
}
```

### 3. Configure the Blueprint Defaults

Create a Blueprint subclass of `AMyCharacter`, select `MovementShake` and set:

 Property | Example | Meaning |
 :--- | :--- | :--- |
 `CameraShake` | Your shake asset | The shake to run. |
 `FastestSpeedScale` | `A = 800`, `B = 1.0` | Full strength at speed `800`. |
 `SlowestSpeedScale` | `A = 0`, `B = 0.2` | Minimum strength. `A` is not used. |

Set the source's attenuation so that it does not weaken the shake at the camera's distance from the capsule.

## Verification
- Play as the character and confirm that the shake is faint while standing and stronger while running.
- Call `MovementShake->Deactivate()` and confirm that the shake stops.
- Run Play-In-Editor with a client and confirm that the client also gets the shake after possession.

## Common Pitfalls
- **Leaving `FastestSpeedScale.A` at zero.** The shake plays at a constant scale of `1` and never follows speed.
- **Adding the component to a non-pawn actor.** No shake ever starts.
- **No movement component, or one added at runtime.** It is only looked up in `BeginPlay`, so the scale does not change.
- **Finite shake asset.** The shake ends and is not restarted.
- **Calling `Activate` for AI.** It does nothing visible, since there is no player camera.

## Next Steps
* [Architecture: Camera Shake](limen-locomotion-system-camera-shake.md)
* [`ULimenCameraShakeComponent` API Reference](limen-locomotion-api-ulimen-camera-shake-component.md)
* [Movement](limen-locomotion-quickstart-movement.md)
* [Module Overview](limen-locomotion-overview.md)
