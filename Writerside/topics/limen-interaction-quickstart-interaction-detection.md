# Interaction Detection

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenInteraction"` to your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "LimenInteraction" });
  ```
- **Required Setup:**
  * An actor in the level that has a `ULimenInteractableComponent`. See the [Interactables Quick Start](limen-interaction-quickstart-interactables.md).
  * A collision channel. The line-trace detector defaults to `ECC_EngineTraceChannel1`. Either set that channel up in your project's collision settings or change it, as the example does (`ECC_Visibility`).
  * No Gameplay Tags, Data Assets or INI entries are read by the detectors.

## Minimal C++ Integration

The example adds a line-trace detector to a character. It configures the detector in a subclass, because the channel and sweep radius are protected members.

### 1. Include the Required Headers
```cpp
#include "Components/Interaction/LimenLineTraceInteractionComponent.h" // Also includes LimenInteractionComponent.h
```

### 2. Core Usage

Configure the detector:

```cpp
// MyInteractionComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/Interaction/LimenLineTraceInteractionComponent.h"
#include "MyInteractionComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class UMyInteractionComponent : public ULimenLineTraceInteractionComponent
{
	GENERATED_BODY()

public:
	UMyInteractionComponent();
};
```

```cpp
// MyInteractionComponent.cpp
#include "MyInteractionComponent.h"

UMyInteractionComponent::UMyInteractionComponent()
{
	InteractionRange = 300.f;                    // Default is 0: nothing would be detected.
	InteractionCollisionChannel = ECC_Visibility; // Walls block it, interactables overlap it.
	LineTraceRadius = 5.f;
}
```

Add it to the character, bind the delegates and drive the session from input:

```cpp
// MyCharacter.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyCharacter.generated.h"

class ULimenInteractableComponent;
class UMyInteractionComponent;

UCLASS()
class AMyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMyCharacter();
	virtual void PossessedBy(AController* NewController) override;

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	void StartInteract();
	void EndInteract();
	void HandleHover(AActor* Actor, ULimenInteractableComponent* Interactable);
	void HandleInteract(AActor* Actor, ULimenInteractableComponent* Interactable);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UMyInteractionComponent> Interaction;
};
```

```cpp
// MyCharacter.cpp
#include "MyCharacter.h"

#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "MyInteractionComponent.h"

AMyCharacter::AMyCharacter()
{
	Interaction = CreateDefaultSubobject<UMyInteractionComponent>(TEXT("Interaction"));
}

void AMyCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// Authority-only; replicated to the owning client.
	Interaction->SetupInteractionParams(NewController, this);
}

void AMyCharacter::BeginPlay()
{
	Super::BeginPlay();

	Interaction->OnInteractableHover.AddUObject(this, &AMyCharacter::HandleHover);
	Interaction->OnInteract.AddUObject(this, &AMyCharacter::HandleInteract);
}

void AMyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &AMyCharacter::StartInteract);
	PlayerInputComponent->BindKey(EKeys::E, IE_Released, this, &AMyCharacter::EndInteract);
}

void AMyCharacter::StartInteract()
{
	Interaction->Interact();
}

void AMyCharacter::EndInteract()
{
	// Required: a new interaction is ignored while the previous one is still active.
	Interaction->StopInteraction();
}

void AMyCharacter::HandleHover(AActor* Actor, ULimenInteractableComponent* Interactable)
{
	if (IsLocallyControlled())
	{
		// Actor and Interactable are null when nothing is targeted.
		UE_LOG(LogTemp, Display, TEXT("Hover: %s"), *GetNameSafe(Actor));
	}
}

void AMyCharacter::HandleInteract(AActor* Actor, ULimenInteractableComponent* Interactable)
{
	UE_LOG(LogTemp, Display, TEXT("Interacted: %s"), *GetNameSafe(Actor));
}
```

### Alternative: proximity detector

The proximity and physics detectors can be added without a subclass, because `SetInteractionRange` is public:

```cpp
#include "Components/Interaction/LimenProximityInteractionComponent.h"

// Member of the owner: UPROPERTY(VisibleAnywhere) TObjectPtr<ULimenProximityInteractionComponent> Proximity;

// In the owner's constructor:
Proximity = CreateDefaultSubobject<ULimenProximityInteractionComponent>(TEXT("Proximity"));
Proximity->SetInteractionRange(250.f); // Set before BeginPlay, so the sphere is built with this radius.

// Later, on the authority, to change the radius at runtime:
Proximity->SetInteractionRange(400.f);
Proximity->RestartInteraction();       // Rebuilds the sphere.
```

The rest of the usage (parameters, delegates, `Interact`, `StopInteraction`) is the same.

## Verification

1. Look at an interactable within 300 units. `Hover: <ActorName>` is logged once.
2. Press `E`. The log shows `Interacted: <ActorName>`, and `LogLimenInteraction` shows `Interacted with: <ActorName>`.
3. Look away while holding `E`. The session ends and the target receives its stop notification.
4. To see the trace, enable **Debug Mode** on the component in the editor.
5. The module's own detector tests are listed under `Limen.Interaction.Detection` in the automation test browser.

## Common Pitfalls

* **Range left at 0.** This is the default for every detector.
* **Missing `SetupInteractionParams`.** Targets receive a null controller and pawn, and physics grabbing is skipped.
* **Never calling `StopInteraction`.** Further `Interact()` calls are ignored while the player keeps looking at the same target.
* **Custom channel without blockers.** If level geometry does not block the chosen channel, targets are detected through walls.
* **Targeted interaction on a client.** `Interact(Actor)` and `Interact(Component)` return `false` without authority. Use the no-argument `Interact()` for player input.
* **Targeted interaction out of view.** The next tick stops a session started with a targeted overload unless the detector also targets that component.
* **Physics detector.** Interactables are reset to `OverlapAllDynamic` on initialization. Give the component a blocking response on the trace channel in `BeginPlay`, enable `bAllowPhysicsInteraction` and simulate physics on that component. A simulating box also needs blocking responses against the world, or it falls through the floor.
* **Growing the proximity range at runtime.** Call `RestartInteraction()` after `SetInteractionRange`.
* **Proximity detection on a client.** The sphere is only created on the authority at `BeginPlay`. For local hover feedback the client receives the server's result through `OnInteractableHover`; call `RestartInteraction()` locally if the client must also track targets itself.
* **Proximity detector on a controller.** The sphere is attached to the owner's root and distances are measured from the owner's location, so put the component on the pawn.

## Next Steps
* [Architecture: Interaction Detection](limen-interaction-system-interaction-detection.md)
* [`ULimenInteractionComponent` API Reference](limen-interaction-api-ulimen-interaction-component.md)
* [Quick Start: Interactables](limen-interaction-quickstart-interactables.md)
