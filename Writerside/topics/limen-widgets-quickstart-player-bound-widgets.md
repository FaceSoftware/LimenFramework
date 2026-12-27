# Player-Bound Widgets

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:**
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "UMG", "Slate", "SlateCore", "LimenWidgets"
  });
  ```
- **Required Setup:** Widget Blueprints derived from the C++ classes below, assigned to the controller's class properties.

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Widgets/LimenBaseHudWidget.h"
#include "Widgets/LimenMenuWrapperWidget.h"
```

### 2. Core Usage

A HUD widget and a pause menu:

```cpp
// MyHudWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenBaseHudWidget.h"
#include "MyHudWidget.generated.h"

UCLASS()
class UMyHudWidget : public ULimenBaseHudWidget
{
	GENERATED_BODY()

protected:
	virtual void PawnBoundUpdated_Implementation(APawn* NewPawn) override;
};
```

```cpp
// MyHudWidget.cpp
#include "MyHudWidget.h"
#include "GameFramework/Pawn.h"

void UMyHudWidget::PawnBoundUpdated_Implementation(APawn* NewPawn)
{
	Super::PawnBoundUpdated_Implementation(NewPawn);
	UE_LOG(LogTemp, Log, TEXT("HUD pawn: %s"), *GetNameSafe(NewPawn));
}
```

```cpp
// MyPauseMenuWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenMenuWrapperWidget.h"
#include "MyPauseMenuWidget.generated.h"

UCLASS()
class UMyPauseMenuWidget : public ULimenMenuWrapperWidget
{
	GENERATED_BODY()

public:
	UMyPauseMenuWidget();

	/** Call from C++ or from a "Resume" button in the Widget Blueprint. */
	UFUNCTION(BlueprintCallable, Category="UI")
	void Resume();

protected:
	virtual void PawnBoundUpdated_Implementation(APawn* NewPawn) override;
	virtual void OnWidgetInitialized_Implementation() override;
};
```

```cpp
// MyPauseMenuWidget.cpp
#include "MyPauseMenuWidget.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

UMyPauseMenuWidget::UMyPauseMenuWidget()
{
}

void UMyPauseMenuWidget::Resume()
{
	ReturnToGame(); // Hides the menu and restores game-only input.
}

void UMyPauseMenuWidget::OnWidgetInitialized_Implementation()
{
	Super::OnWidgetInitialized_Implementation();
	UE_LOG(LogTemp, Log, TEXT("Pause menu initialized"));
}

void UMyPauseMenuWidget::PawnBoundUpdated_Implementation(APawn* NewPawn)
{
	Super::PawnBoundUpdated_Implementation(NewPawn);

	// Use the getter: the BoundPlayerController member is not accessible here.
	const APlayerController* Controller = GetBoundPlayerController();
	UE_LOG(LogTemp, Log, TEXT("Menu bound to %s / %s"), *GetNameSafe(Controller), *GetNameSafe(NewPawn));
}
```

The owning controller:

```cpp
// MyPlayerController.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MyPlayerController.generated.h"

class UMyHudWidget;
class UMyPauseMenuWidget;

UCLASS()
class AMyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	void TogglePauseMenu();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category="UI")
	TSubclassOf<UMyHudWidget> HudClass;

	UPROPERTY(EditDefaultsOnly, Category="UI")
	TSubclassOf<UMyPauseMenuWidget> PauseMenuClass;

	UPROPERTY(Transient)
	TObjectPtr<UMyHudWidget> Hud;

	UPROPERTY(Transient)
	TObjectPtr<UMyPauseMenuWidget> PauseMenu;
};
```

```cpp
// MyPlayerController.cpp
#include "MyPlayerController.h"
#include "MyHudWidget.h"
#include "MyPauseMenuWidget.h"

void AMyPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	if (HudClass)
	{
		Hud = CreateWidget<UMyHudWidget>(this, HudClass);
		Hud->BindPlayerController(this);
		Hud->ShowWidget();
	}

	if (PauseMenuClass)
	{
		PauseMenu = CreateWidget<UMyPauseMenuWidget>(this, PauseMenuClass);
		PauseMenu->BindPlayerController(this);
	}
}

void AMyPlayerController::TogglePauseMenu()
{
	if (!PauseMenu)
	{
		return;
	}

	if (PauseMenu->IsShowing())
	{
		PauseMenu->Resume();
	}
	else if (PauseMenu->ShowWidget())
	{
		SetInputMode(FInputModeGameAndUI());
		SetShowMouseCursor(true);
	}
}
```

Showing a widget never changes the input mode or cursor. Only the wrapper's `ReturnToGame` restores game input.

## Verification

1. Start play. Both widgets log the bound pawn (`nullptr` if none is possessed yet), and `Pause menu initialized` is logged once.
2. Possess another pawn. Both log the new pawn.
3. Call `TogglePauseMenu()`. The menu appears above the HUD (Z-order 10 over 1) with a mouse cursor.
4. Call `TogglePauseMenu()` again. The menu hides and the cursor disappears.

## Common Pitfalls

* **Nothing binds automatically.** Without `BindPlayerController`, no events fire.
* **The pawn is not ready in `PlayerControllerBound`** on game menus. Use `PawnBoundUpdated`.
* **Always call `Super` in wrapper overrides.** `OnWidgetInitialized` depends on the parent `PlayerControllerBound` and `PawnBoundUpdated` implementations.
* **Do not call `ReturnToGame` during a menu animation.** Game input is restored but the menu stays visible.
* **Always handle a null pawn.**
* **Re-adding a removed HUD widget** requires another `BindPlayerController` call, because `NativeDestruct` unbinds it.
* **Removed game menus keep receiving possession events.** Call `BindPlayerController(nullptr)` to detach.

## Next Steps
* [Architecture: Player-Bound Widgets](limen-widgets-system-player-bound-widgets.md)
* [`ULimenBaseHudWidget` API Reference](limen-widgets-api-ulimen-base-hud-widget.md)
* [`ULimenMenuWrapperWidget` API Reference](limen-widgets-api-ulimen-menu-wrapper-widget.md)
* [Widget Lifecycle](limen-widgets-quickstart-widget-lifecycle.md)
