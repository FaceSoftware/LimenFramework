# HUD Widgets

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** add these modules to your target's `.Build.cs`. `LimenWidgets` and `UMG` are listed because your widget and HUD code use their types directly:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenGameFramework", "LimenWidgets", "UMG" });
  ```
- **Required Setup:**
  - A widget class `UMyHealthWidget` deriving from `ULimenBaseHudWidget`, with a Widget Blueprint based on it.
  - A Blueprint subclass of `AMyHUD` with `HealthWidgetClass` assigned, set as your game mode's HUD class. This is mandatory: `ALimenBaseHUD` is abstract, so the game mode's default HUD class cannot be spawned.

## Minimal C++ Integration

Replace `MYGAME_API` with your module's export macro. `MyHealthWidget.h` is your own header; it includes the `ULimenBaseHudWidget` header from `LimenWidgets`.

<!-- TODO: verify the include path of ULimenBaseHudWidget; it is only forward declared in LimenGameFramework -->

### 1. Include the Required Headers

```cpp
#include "HUD/LimenBaseHUD.h"
#include "MyHealthWidget.h"
```

### 2. Core Usage

`MyHUD.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "HUD/LimenBaseHUD.h"
#include "MyHealthWidget.h"
#include "MyHUD.generated.h"

UCLASS()
class MYGAME_API AMyHUD : public ALimenBaseHUD
{
	GENERATED_BODY()

public:
	// Generates ShowHealthWidget, HideHealthWidget, IsHealthWidgetVisible and GetHealthWidget.
	DECLARE_WIDGET_ACCESSORS(UMyHealthWidget, HealthWidget)

protected:
	virtual void InitializeWidgets() override;
	virtual void HudInitialized(APlayerController* PlayerController) override;
	virtual void DestroyWidgets() override;

	UPROPERTY(EditDefaultsOnly, Category="Widgets")
	TSoftClassPtr<UMyHealthWidget> HealthWidgetClass;

private:
	TStrongObjectPtr<UMyHealthWidget> HealthWidget;
};
```

`MyHUD.cpp`

```cpp
#include "MyHUD.h"

void AMyHUD::InitializeWidgets()
{
	Super::InitializeWidgets();

	HealthWidget = CreateHudWidgetStrongPtr<UMyHealthWidget>(HealthWidgetClass);
}

void AMyHUD::HudInitialized(APlayerController* PlayerController)
{
	Super::HudInitialized(PlayerController);

	ShowHealthWidget();
}

void AMyHUD::DestroyWidgets()
{
	// Release the strong pointer before the base class clears the tracked widgets.
	CleanupWidget(HealthWidget);

	Super::DestroyWidgets();
}
```

Toggling the widget from a player controller:

```cpp
if (AMyHUD* HUD = GetHUD<AMyHUD>())
{
	if (HUD->IsHealthWidgetVisible())
	{
		HUD->HideHealthWidget();
	}
	else
	{
		HUD->ShowHealthWidget();
	}
}
```

## Verification

- The widget appears as soon as the player's HUD is created.
- `IsHealthWidgetVisible()` returns `true` after showing and `false` after hiding.
- With the health widget visible, `HideHUD()` hides it and `ShowHUD()` restores it.
- Respawning or repossessing leaves exactly one health widget on screen.

## Common Pitfalls

- **Custom player controller required.** Widgets are built by `ALimenPlayerControllerBase`. With another controller class, call `UpdateWidgets` on the HUD yourself.
- **State lost on rebuild.** Widgets are recreated on pawn and player state changes. Do not store game state in them.
- **Mixing hide methods.** `HideHealthWidget` forgets the active widget, so a later `ShowHUD` does not restore it. `HideHUD` keeps it.
- **Gameplay widget slot.** `ShowGameplayWidget` / `HideCurrentGameplayWidget` manage one transient widget. `HideHUD` and the force lock do not affect it.
- **Force lock.** After `ForceHUDState(true)` you also cannot hide widgets.
- **Unassigned class.** `HealthWidget` stays null and the accessors do nothing.

## Next Steps

* [Architecture: HUD Widgets](limen-game-framework-system-hud-widgets.md)
* [`ALimenBaseHUD` API Reference](limen-game-framework-api-limen-base-hud.md)
* [Module Overview](limen-game-framework-overview.md)
