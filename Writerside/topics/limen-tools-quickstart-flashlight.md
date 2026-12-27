# Flashlight

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenTools"` and `"LimenCore"` to your `.Build.cs`. `LimenCore` provides the cone trace component:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenCore", "LimenTools" });
  ```
- **Required Setup:** Targets must be reachable by a line trace on the cone trace component's `LineTraceCollisionChannel`, with nothing blocking it.

## Minimal C++ Integration

This character spawns a flashlight, carries it, and listens for a target being lit. Replace `MYGAME_API` with your module's export macro.

### 1. Include the Required Headers
```cpp
#include "Actors/LimenFlashlight.h"
#include "Components/LimenConeTraceComponent.h"
```

### 2. Core Usage

`FlashlightCharacter.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FlashlightCharacter.generated.h"

class ALimenFlashlight;

UCLASS()
class MYGAME_API AFlashlightCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;

	/** Call this from your input handling. */
	void ToggleFlashlight();

private:
	/** Actor to report when the beam reaches it. Set it on the placed character. */
	UPROPERTY(EditInstanceOnly)
	TObjectPtr<AActor> Target;

	UPROPERTY()
	TObjectPtr<ALimenFlashlight> Flashlight;

	UFUNCTION()
	void HandleLitUpdate(AActor* Actor, const bool bIsInside);
};
```

`FlashlightCharacter.cpp`:

```cpp
#include "FlashlightCharacter.h"

#include "Actors/LimenFlashlight.h"
#include "Components/LimenConeTraceComponent.h"
#include "Engine/World.h"

void AFlashlightCharacter::BeginPlay()
{
	Super::BeginPlay();

	Flashlight = GetWorld()->SpawnActor<ALimenFlashlight>(GetActorLocation(), GetActorRotation());
	if (!Flashlight)
	{
		return;
	}

	// The module does not set the spotlight's mobility. A carried light must be movable.
	Flashlight->GetRootComponent()->SetMobility(EComponentMobility::Movable);

	// Attach the whole actor: detection uses the actor's location and forward vector.
	Flashlight->AttachToActor(this, FAttachmentTransformRules::SnapToTargetNotIncludingScale);

	ULimenConeTraceComponent* ConeTrace = Flashlight->GetConeTraceComponent();
	ConeTrace->AddLineTraceActorToIgnore(this);
	ConeTrace->OnConeCollisionUpdate.AddDynamic(this, &ThisClass::HandleLitUpdate);

	if (Target)
	{
		ConeTrace->AddActorToCheck(Target);
	}
}

void AFlashlightCharacter::ToggleFlashlight()
{
	if (Flashlight)
	{
		const bool bIsOn = Flashlight->ToggleTool();
		UE_LOG(LogTemp, Log, TEXT("Flashlight %s"), bIsOn ? TEXT("on") : TEXT("off"));
	}
}

void AFlashlightCharacter::HandleLitUpdate(AActor* Actor, const bool bIsInside)
{
	UE_LOG(LogTemp, Log, TEXT("%s %s the beam"),
		*GetNameSafe(Actor), bIsInside ? TEXT("entered") : TEXT("left"));
}
```

To set the light's brightness, angle, or range, create a Blueprint subclass of `ALimenFlashlight` and spawn that class instead.

## Verification

Place the character, assign `Target`, and call `ToggleFlashlight()` while facing the target within the light's attenuation radius. The beam appears and the log reports that the target `entered the beam`. Turning away, or switching the flashlight off, reports that it `left the beam`.

## Common Pitfalls

* **No notifications.** Nothing is tracked until you call `AddActorToCheck`.
* **Light not movable.** `ALimenFlashlight` keeps the engine's default mobility for the spotlight. Set it to `Movable`, in code or in a Blueprint subclass, before carrying the flashlight.
* **Beam and detection disagree.** Rotating or offsetting only the spotlight has no effect on detection. Rotate the flashlight actor. This example follows the character's rotation, not the camera pitch; attach to or rotate with your view if the beam should follow the camera.
* **Target never lit.** The test uses the target's origin, and any blocking hit other than the flashlight or the target hides it. Ignore the holder as shown.
* **Ignore list added too early.** Call `AddLineTraceActorToIgnore` after the flashlight has begun play.
* **Overriding `OnActorLitUpdate` in C++.** It is a `BlueprintImplementableEvent`. Bind to `OnConeCollisionUpdate` instead.
* **Custom root component.** Attach `Light` to the new root in your subclass constructor.
* **Expecting battery drain.** None is built in. See the [Battery Quick Start](limen-tools-quickstart-battery.md).
* **Losing a saved "off" state.** A loaded record switches the light by itself. With `bStartActive` set, apply the record after the flashlight has begun play, or `BeginPlay` turns it back on. See [Save and restore](limen-tools-system-tool-activation.md#save-and-restore).

<!-- TODO: verify the ULimenConeTraceComponent calls and behavior used on this page (AddLineTraceActorToIgnore, AddActorToCheck, OnConeCollisionUpdate notifications); its header is in LimenCore, outside this module -->

## Next Steps
* [Architecture: Flashlight](limen-tools-system-flashlight.md)
* [`ULimenConeTraceComponent` API Reference](limen-core-api-limen-cone-trace-component.md)
* [Module Overview](limen-tools-overview.md)
