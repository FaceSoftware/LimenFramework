# Interactables

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenInteraction"` to your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenCore", "LimenSaveSystem", "LimenInteraction" });
  ```
- **Required Setup:**
  * A detector on the player pawn. See the [Interaction Detection Quick Start](limen-interaction-quickstart-interaction-detection.md).
  * The detector's collision channel must not be ignored by the interactable, which uses the `OverlapAllDynamic` profile. The detection Quick Start uses `ECC_Visibility`.
  * A distinct **Unique Name** on each placed instance if you save its state.

## Minimal C++ Integration

The first example creates a lever with a prompt, based on `ALimenInteractable`. The second creates a display case with a cinematic close-up.

### 1. Include the Required Headers
```cpp
#include "Interactables/LimenInteractable.h"
#include "Components/Interactable/LimenInteractableComponent.h"
#include "Components/Interactable/LimenInteractablePromptComponent.h"
#include "Components/Interactable/LimenCinematicInteractableComponent.h" // Cinematic example only
#include "Actors/LimenGameplayActor.h"                                   // Cinematic example only (LimenCore)
```

### 2. Core Usage

```cpp
// MyLever.h
#pragma once

#include "CoreMinimal.h"
#include "Interactables/LimenInteractable.h"
#include "MyLever.generated.h"

class ULimenInteractableComponent;
class ULimenInteractablePromptComponent;

UCLASS()
class AMyLever : public ALimenInteractable
{
	GENERATED_BODY()

public:
	AMyLever();

protected:
	virtual void HoverStart(AController* InController, APawn* InPawn) override;
	virtual void Interact(AController* InController, APawn* InPawn) override;
	virtual void InteractionStopped(AController* InController, APawn* InPawn) override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ULimenInteractableComponent> Area;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ULimenInteractablePromptComponent> Prompt;
};
```

```cpp
// MyLever.cpp
#include "MyLever.h"

#include "Components/Interactable/LimenInteractableComponent.h"
#include "Components/Interactable/LimenInteractablePromptComponent.h"

AMyLever::AMyLever()
{
	bReplicates = true;

	// Components created here are bound automatically in PostInitializeComponents.
	Area = CreateDefaultSubobject<ULimenInteractableComponent>(TEXT("Area"));
	if (GetRootComponent()) { Area->SetupAttachment(GetRootComponent()); }
	else { RootComponent = Area; }
	Area->SetBoxExtent(FVector(40.f));

	Prompt = CreateDefaultSubobject<ULimenInteractablePromptComponent>(TEXT("Prompt"));
	Prompt->SetPromptText(NSLOCTEXT("MyGame", "PullLever", "Pull lever"));
}

void AMyLever::HoverStart(AController* InController, APawn* InPawn)
{
	UE_LOG(LogTemp, Display, TEXT("%s"), *Prompt->GetPromptText().ToString());
}

void AMyLever::Interact(AController* InController, APawn* InPawn)
{
	const bool bFirstUse = !HasBeenInteracted();

	Super::Interact(InController, InPawn); // Records the "has been used" state.

	UE_LOG(LogTemp, Display, TEXT("Lever pulled (first use: %d)"), bFirstUse ? 1 : 0);
}

void AMyLever::InteractionStopped(AController* InController, APawn* InPawn)
{
	Super::InteractionStopped(InController, InPawn);

	UE_LOG(LogTemp, Display, TEXT("Lever released"));
}
```

Place the lever in the level.

### 3. Optional: Cinematic Close-up

Use a `ULimenCinematicInteractableComponent` instead of the plain component, assign it an item, and drive the sequence from its trigger delegate. This example targets a single local player.

```cpp
// MyDisplayCase.h
#pragma once

#include "CoreMinimal.h"
#include "Interactables/LimenInteractable.h"
#include "MyDisplayCase.generated.h"

class ALimenGameplayActor;
class APawn;
class APlayerController;
class ULimenCinematicInteractableComponent;

UCLASS()
class AMyDisplayCase : public ALimenInteractable
{
	GENERATED_BODY()

public:
	AMyDisplayCase();

	/** Call from the player controller or UI while the cinematic is running. */
	UFUNCTION(BlueprintCallable)
	void ExitCinematic();

protected:
	virtual void BeginPlay() override;

private:
	void HandleCinematicTriggered(APlayerController* PlayerController, APawn* PlayerPawn);
	void HandleCinematicEnd(APlayerController* PlayerController, APawn* PlayerPawn);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ULimenCinematicInteractableComponent> Cinematic;

	/** Actor shown during the close-up. Assign in the level. */
	UPROPERTY(EditInstanceOnly)
	TObjectPtr<ALimenGameplayActor> DisplayItem;

	bool bCinematicRunning = false;
};
```

```cpp
// MyDisplayCase.cpp
#include "MyDisplayCase.h"

#include "Actors/LimenGameplayActor.h"
#include "Components/Interactable/LimenCinematicInteractableComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

AMyDisplayCase::AMyDisplayCase()
{
	bReplicates = true;

	Cinematic = CreateDefaultSubobject<ULimenCinematicInteractableComponent>(TEXT("Cinematic"));
	if (GetRootComponent()) { Cinematic->SetupAttachment(GetRootComponent()); }
	else { RootComponent = Cinematic; }
	Cinematic->SetBoxExtent(FVector(40.f));
	Cinematic->AttachSubComponents(); // Construction-time attachment of the camera and item socket.
}

void AMyDisplayCase::BeginPlay()
{
	Super::BeginPlay();

	Cinematic->OnCinematicTriggered.AddUObject(this, &AMyDisplayCase::HandleCinematicTriggered);
	Cinematic->OnCinematicEnd.AddUObject(this, &AMyDisplayCase::HandleCinematicEnd);
}

void AMyDisplayCase::HandleCinematicTriggered(APlayerController* PlayerController, APawn* PlayerPawn)
{
	// The controller is null for AI. Do not restart while running or blending out.
	if (!PlayerController || !PlayerPawn || !DisplayItem || bCinematicRunning) { return; }

	bCinematicRunning = true;
	Cinematic->AddItem(DisplayItem);                      // Required before every StartCinematic.
	Cinematic->StartCinematic(PlayerController, PlayerPawn);
	Cinematic->NotifyInteract();                          // Fires the deferred OnInteract.
}

void AMyDisplayCase::HandleCinematicEnd(APlayerController* PlayerController, APawn* PlayerPawn)
{
	bCinematicRunning = false;
}

void AMyDisplayCase::ExitCinematic()
{
	// StopCinematic must not be called when no cinematic is running.
	if (bCinematicRunning) { Cinematic->StopCinematic(); }
}
```

Input on the player pawn is disabled during the cinematic, so bind the exit action on the player controller or in UI. A key release bound on the pawn may not arrive either, so also call `StopInteraction()` on the player's detector when you exit.

## Verification

1. Look at the lever. The prompt text is logged.
2. Interact. `Lever pulled (first use: 1)` is logged, then `first use: 0` on later uses.
3. Release the input. `Lever released` is logged.
4. Interact with the display case. The view blends to it over 3 seconds (the default) and the item is added to gameplay.
5. Call `ExitCinematic`. The view blends back, then pawn input returns and `RemoveFromGameplay()` is called on the item.

## Common Pitfalls

* **Adding components at runtime.** `ALimenInteractable` only binds components present in `PostInitializeComponents`.
* **Collision settings reset.** The interactable component applies `OverlapAllDynamic` when it initializes. Change responses at runtime if you need different ones.
* **Redundant `Activate`.** Calling `Activate` on an already active interactable restores previously recorded collision values and discards your runtime changes.
* **Missing `Super::Interact`.** `HasBeenInteracted()` stays `false`.
* **Shared save identity.** Leaving **Unique Name** empty gives every instance the identifier `None`.
* **Typed component query.** `GetInteractableComponents<DerivedType>()` returns only matching components. Include the derived component's header where you call it.
* **Stopping a cinematic that is not running.** `StopCinematic` does not check its stored player controller.
* **Restarting during the blend-out.** `StartCinematic` does not cancel the pending stop timer; wait for `OnCinematicEnd`.
* **Destroying or re-triggering a cinematic.** Stop a running cinematic before destroying its actor, and do not let other controllers interact with it while it runs.
* **Item setup.** `AddItem` uses `verify` on attaching and teleporting, so the item needs a movable root component.
* **Multiplayer callbacks.** Handlers run on the server and again on clients; other players' controllers are null on your client.

## Next Steps
* [Architecture: Interactables](limen-interaction-system-interactables.md)
* [`ALimenInteractable` API Reference](limen-interaction-api-alimen-interactable.md)
* [Quick Start: Items and Item Actions](limen-interaction-quickstart-items.md)
