# Character Base

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** add these modules to your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "LimenGameFramework", "LimenAbilitySystem", "LimenNotifications", "LimenWidgets", "UMG"
  });
  ```
- **Required Setup:** use a HUD subclass with a `ULimenNotificationComponent` if you want notifications (shown below).

## Minimal C++ Integration

Replace `MYGAME_API` with your module's export macro.

### 1. Include the Required Headers

```cpp
#include "Pawn/LimenCharacterBase.h"
#include "Components/LimenAbilityComponent.h"
#include "Components/LimenNotificationComponent.h"
```

### 2. Core Usage

`MyCharacter.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Pawn/LimenCharacterBase.h"
#include "MyCharacter.generated.h"

struct FNotificationParams;

UCLASS()
class MYGAME_API AMyCharacter : public ALimenCharacterBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	void InspectAhead();

	bool NotifyOwningPlayer(const FNotificationParams& Params);

	// Call on the server.
	void SetCutsceneActive(const bool bActive);

protected:
	virtual void SetupAbilityComponent(ULimenAbilityComponent* InAbilityComponent) override;
};
```

`MyCharacter.cpp`

```cpp
#include "MyCharacter.h"

#include "Components/LimenAbilityComponent.h"
#include "DrawDebugHelpers.h"

void AMyCharacter::SetupAbilityComponent(ULimenAbilityComponent* InAbilityComponent)
{
	Super::SetupAbilityComponent(InAbilityComponent);
	UE_LOG(LogTemp, Log, TEXT("Ability component ready on %s"), *GetName());
}

void AMyCharacter::InspectAhead()
{
	const FVector Target = GetLookTarget(1000.f);
	DrawDebugLine(GetWorld(), GetPawnViewLocation(), Target, FColor::Green, false, 2.f);
}

bool AMyCharacter::NotifyOwningPlayer(const FNotificationParams& Params)
{
	// Returns false without a local player HUD that has a notification component.
	return QueueNotification(Params);
}

void AMyCharacter::SetCutsceneActive(const bool bActive)
{
	// SetCinematicMode asserts authority.
	if (!HasAuthority()) { return; }

	SetCinematicMode(bActive, /*bHidePlayer*/ false, /*bAffectsHUD*/ true,
		/*bAffectsMovement*/ true, /*bAffectsTurning*/ true);
}
```

`MyHUD.h` supplies the notification component:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "HUD/LimenBaseHUD.h"
#include "MyHUD.generated.h"

class ULimenNotificationComponent;

UCLASS()
class MYGAME_API AMyHUD : public ALimenBaseHUD
{
	GENERATED_BODY()

public:
	AMyHUD();

private:
	UPROPERTY()
	TObjectPtr<ULimenNotificationComponent> NotificationComponent;
};
```

`MyHUD.cpp`

```cpp
#include "MyHUD.h"

#include "Components/LimenNotificationComponent.h"

AMyHUD::AMyHUD()
{
	NotificationComponent = CreateDefaultSubobject<ULimenNotificationComponent>(TEXT("NotificationComponent"));
}
```

<!-- TODO: verify ULimenNotificationComponent (LimenNotifications) needs no further configuration to display notifications -->

In your game mode constructor:

```cpp
DefaultPawnClass = AMyCharacter::StaticClass();
HUDClass = AMyHUD::StaticClass();
```

## Verification

- The character moves with `ULimenMovementComponent`, visible in the component list at runtime.
- `InspectAhead()` draws a green line from the eyes to the first visible surface.
- `NotifyOwningPlayer` returns `true` on the owning player's machine, and no `Could not find a notification component` error is logged.
- `SetCutsceneActive(true)` blocks movement and turning and hides the HUD's active widget. `SetCutsceneActive(false)` restores them.
- `Ability component ready on ...` is logged if the ability component broadcasts its ready delegate.

## Common Pitfalls

- **Missing notification component.** `ALimenBaseHUD` does not create one.
- **Server-side notifications.** A server has no HUD for remote players, so `QueueNotification` returns `false`. Call notification logic on the owning client.
- **Jumping while crouched.** This is permitted by the override. Add your own check if you do not want it.
- **`SetCinematicMode` on a client.** It asserts. Call it on the server only.
- **HUD rebuild during a cinematic.** A pawn or player state change can show widgets again.

## Next Steps

* [Architecture: Character Base](limen-game-framework-system-character-base.md)
* [`ALimenCharacterBase` API Reference](limen-game-framework-api-limen-character-base.md)
* [Module Overview](limen-game-framework-overview.md)
