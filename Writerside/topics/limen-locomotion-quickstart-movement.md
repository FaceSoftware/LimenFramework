# Movement

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Required Setup:** No Gameplay Tags, Project Settings, data assets or INI entries.
- **Module Dependency:** Add these to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "AIModule",
      "LimenCore", "LimenLocomotion"
  });
  ```

## Minimal C++ Integration

The example replaces a character's movement component, exposes sprint and slow walk handlers, listens for modifier changes and allows crouch jumping.

### 1. Include the Required Headers
```cpp
#include "Components/LimenMovementComponent.h"
#include "GameFramework/Character.h"
```

### 2. Core Usage

`MyCharacter.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Components/LimenMovementComponent.h"
#include "GameFramework/Character.h"
#include "MyCharacter.generated.h"


UCLASS()
class AMyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	explicit AMyCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	virtual void PostInitializeComponents() override;

	// Bind these to your input actions.
	void StartSprint();
	void StopSprint();
	void StartSlowWalk();
	void StopSlowWalk();

protected:
	virtual bool CanJumpInternal_Implementation() const override;

private:
	ULimenMovementComponent* GetLimenMovement() const;
	void HandleWalkModifierChanged(const ULimenMovementComponent::EWalkModifier NewModifier);
};
```

`MyCharacter.cpp`

```cpp
#include "MyCharacter.h"


AMyCharacter::AMyCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<ULimenMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	ULimenMovementComponent* Movement = GetLimenMovement();
	Movement->MaxWalkSpeed = 350.f;
	Movement->SetMaxSprintSpeed(700.f);
	Movement->SetCrouchSprintSpeed(350.f);
	Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
}

void AMyCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// Bound before BeginPlay so that a default modifier is also received.
	GetLimenMovement()->OnWalkModifierChanged.AddUObject(this, &AMyCharacter::HandleWalkModifierChanged);
}

void AMyCharacter::StartSprint()
{
	GetLimenMovement()->SetSprintMode(true);
}

void AMyCharacter::StopSprint()
{
	// Only leave sprint, so that an active slow walk is not cancelled.
	if (GetLimenMovement()->GetWalkModifier() == ULimenMovementComponent::EWalkModifier::Sprint)
	{
		GetLimenMovement()->SetSprintMode(false);
	}
}

void AMyCharacter::StartSlowWalk()
{
	GetLimenMovement()->SetSlowWalkMode(true);
}

void AMyCharacter::StopSlowWalk()
{
	if (GetLimenMovement()->GetWalkModifier() == ULimenMovementComponent::EWalkModifier::SlowWalk)
	{
		GetLimenMovement()->SetSlowWalkMode(false);
	}
}

bool AMyCharacter::CanJumpInternal_Implementation() const
{
	// ACharacter rejects crouched jumps here; the component decides instead.
	return JumpIsAllowedInternal();
}

ULimenMovementComponent* AMyCharacter::GetLimenMovement() const
{
	return CastChecked<ULimenMovementComponent>(GetCharacterMovement());
}

void AMyCharacter::HandleWalkModifierChanged(const ULimenMovementComponent::EWalkModifier NewModifier)
{
	const bool bSprinting = NewModifier == ULimenMovementComponent::EWalkModifier::Sprint;
	UE_LOG(LogTemp, Log, TEXT("%s sprint: %d"), *GetName(), bSprinting);
}
```

Call the input handlers on the machine that controls the character. The component sends the modifier to the server, so you do not need your own RPC.

### 3. AI Sprinting

1. Give the AI pawn a `ULimenMovementComponent`, as above, and possess it with an `AAIController`.
2. In the Behavior Tree, add the `ULimenBTTask_SetFastMovement` task before the move you want to speed up.
3. Set `Activate` to `true`, or point it at a Bool blackboard key.
4. Add a second instance with `Activate` set to `false` where the AI should slow down again.

## Verification
- After `StartSprint()`, `GetCharacterMovement()->MaxWalkSpeed` reads `700` and the log prints `sprint: 1`.
- After `StopSprint()`, `MaxWalkSpeed` returns to `350`.
- Enable `bLogCurrentSpeed` in the component's defaults to watch the horizontal speed on the server.
- With two clients, the other client's copy of the character also prints `sprint: 1` when the sprint replicates.
- With `Net PktLag` set in Play-In-Editor, sprinting on a client produces no repeated position corrections.

## Common Pitfalls
- **Calling before `BeginPlay`.** `BeginPlay` replaces the modifier with the configured default. To start sprinting, set `bSprintingEnabledByDefault` instead.
- **Changing `MaxWalkSpeed` during a modifier.** The next modifier change overwrites it, and returning to `None` restores the value cached when the modifier started.
- **Changing sprint speed mid-sprint.** The new speed applies on the next switch to `Sprint`.
- **Driving a player's sprint from the server.** The client's next move overwrites it. To stop a sprint for stamina, stop it on the owning client.
- **Expecting the delegate only from local input.** It also fires on simulated proxies when the modifier replicates, and on the owning client during correction replays.
- **Forgetting `CanJumpInternal_Implementation`.** Crouched jumps stay blocked by `ACharacter`.
- **Reading `bEnableSurfing` by its name.** The default `false` removes the engine's slope boost limit, and `true` restores stock engine sliding.

## Next Steps
* [Architecture: Movement](limen-locomotion-system-movement.md)
* [`ULimenMovementComponent` API Reference](limen-locomotion-api-ulimen-movement-component.md)
* [Step Audio](limen-locomotion-quickstart-step-audio.md)
* [Module Overview](limen-locomotion-overview.md)
