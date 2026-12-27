# Footstep Audio

## Prerequisites
- **Plugin:** `LimenFMOD` enabled in your `.uproject` or `.uplugin`. It depends on the `FMODStudio` and `LimenCore` plugins.
- **Module Dependency:** Add the following to your target module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "PhysicsCore", "FMODStudio", "LimenFMOD" });
  ```
- **Required Setup:**
  - Physical materials assigned to your floor surfaces.
  - One FMOD event per surface type, with the banks loaded.
  - A character with a `UCharacterMovementComponent`.

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Components/LimenFMODStepAudioComponent.h"
#include "Components/CapsuleComponent.h"
```

### 2. Core Usage

`MyCharacter.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyCharacter.generated.h"

class ULimenFMODStepAudioComponent;

UCLASS()
class AMyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMyCharacter();
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Audio", meta=(AllowPrivateAccess="true"))
	TObjectPtr<ULimenFMODStepAudioComponent> StepAudio;
};
```

`MyCharacter.cpp`:

```cpp
#include "MyCharacter.h"

#include "Components/CapsuleComponent.h"
#include "Components/LimenFMODStepAudioComponent.h"

AMyCharacter::AMyCharacter()
{
	StepAudio = CreateDefaultSubobject<ULimenFMODStepAudioComponent>(TEXT("StepAudio"));
	StepAudio->SetupAttachment(GetRootComponent());

	// Makes movement floor hits report a physical material.
	GetCapsuleComponent()->bReturnMaterialOnMove = true;
}

void AMyCharacter::BeginPlay()
{
	// Component BeginPlay caches the movement component here.
	Super::BeginPlay();

	// Auto-activation is off.
	StepAudio->Activate(true);
}
```

<!-- TODO: verify engine behavior: bReturnMaterialOnMove is required for CurrentFloor.HitResult.PhysMaterial to be populated -->

### 3. Configure the mappings

`SoundSettingsList` and `DistanceBetweenSteps` can only be edited on class defaults. Create a Blueprint subclass of `AMyCharacter`, select **StepAudio**, then:

1. Add one **Sound Settings List** entry per surface, each with a **Physical Material** and **Steps Audio** event.
2. Set **Distance Between Steps** to your character's stride. The default is `40`.
3. Use one-shot FMOD events. A looping event is not stopped when the stride ends.

To stop and resume footsteps, for example during a cutscene:

```cpp
StepAudio->Deactivate();
StepAudio->Activate(true);
```

## Verification

1. Walk across two surfaces with different physical materials. Each should play its own event at a regular spacing.
2. Jump. No steps should play while airborne.
3. If you hear nothing, break in `FindFloorMaterialAudio` from a subclass and check that the material passed in is the one you mapped.

The module writes no log messages for this system.

## Common Pitfalls

* **Never calling `Activate`:** the component does not auto-activate.
* **Capsule not returning materials:** lookups receive no material, so only an entry with an empty **Physical Material** can match.
* **Owner is not a character:** the lookup for `UCharacterMovementComponent` fails silently.
* **Mappings edited on a placed instance:** the two settings are `EditDefaultsOnly`.
* **Spacing set to `0`:** this disables footsteps.
* **Expecting a default sound:** unmapped materials are silent unless you override `FindFloorMaterialAudio`.
* **Pause behavior:** the inherited pause following has the same limits as [Pause-Aware Audio](limen-fmod-system-pause-aware-audio.md).

## Next Steps
* [Architecture: Footstep Audio](limen-fmod-system-footstep-audio.md)
* [Audio Volumes](limen-fmod-quickstart-audio-volumes.md)
* [Module Overview](limen-fmod-module-overview.md)
