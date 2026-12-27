# Widget Lifecycle

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenWidgets"` and the engine modules its headers use to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "UMG", "Slate", "SlateCore", "LimenWidgets"
  });
  ```
- **Required Setup:** For animated transitions, create a Widget Blueprint derived from your class and name its animations `ShowAnimation` and `HideAnimation`. Without them, transitions complete immediately.

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Widgets/LimenWidget.h"
```

### 2. Core Usage

The widget:

```cpp
// MyPopupWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenWidget.h"
#include "MyPopupWidget.generated.h"

UCLASS()
class UMyPopupWidget : public ULimenWidget
{
	GENERATED_BODY()

public:
	explicit UMyPopupWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void WidgetVisible() override;
};
```

```cpp
// MyPopupWidget.cpp
#include "MyPopupWidget.h"

UMyPopupWidget::UMyPopupWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	SetWidgetLevel(20); // Popup range
}

void UMyPopupWidget::WidgetVisible()
{
	Super::WidgetVisible();
	// Refresh the popup content here.
}
```

The owner:

```cpp
// MyPlayerController.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MyPlayerController.generated.h"

class UMyPopupWidget;

UCLASS()
class AMyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	void OpenPopup();
	void ClosePopup();

protected:
	UPROPERTY(EditDefaultsOnly, Category="UI")
	TSubclassOf<UMyPopupWidget> PopupClass;

	UPROPERTY(Transient)
	TObjectPtr<UMyPopupWidget> Popup;

	void HandlePopupShown();
	void HandlePopupHidden();
};
```

```cpp
// MyPlayerController.cpp
#include "MyPlayerController.h"
#include "MyPopupWidget.h"

void AMyPlayerController::OpenPopup()
{
	if (!IsLocalController() || !PopupClass)
	{
		return;
	}

	Popup = ULimenWidget::IsWidgetValid<UMyPopupWidget>(Popup, this, PopupClass, /*bCreateIfNot=*/true);
	Popup->ShowWidget(FLimenWidgetShown::CreateUObject(this, &AMyPlayerController::HandlePopupShown));
}

void AMyPlayerController::ClosePopup()
{
	if (IsValid(Popup))
	{
		Popup->HideWidget(FLimenWidgetHidden::CreateUObject(this, &AMyPlayerController::HandlePopupHidden));
	}
}

void AMyPlayerController::HandlePopupShown()
{
	UE_LOG(LogTemp, Log, TEXT("Popup shown"));
}

void AMyPlayerController::HandlePopupHidden()
{
	UE_LOG(LogTemp, Log, TEXT("Popup hidden"));
}
```

## Verification

1. Call `OpenPopup()`. The output log shows `Widget added to viewport with ZOrder = 20` (category `LogLimenCore`), followed by `Popup shown`.
2. Call `ClosePopup()`. `Popup hidden` is logged after `HideAnimation` ends, and `Popup->IsHiding()` returns `true`.
3. Call `OpenPopup()` again. The same instance is shown, and the "added to viewport" line is not repeated.

## Common Pitfalls

* **A request during an animation is ignored.** `ShowWidget` and `HideWidget` return `false`, and the callback overloads drop the callback. Use `ForceShowWidget` / `ForceHideWidget` to interrupt the opposite animation.
* **`IsHiding()` is not "hide in progress".** It becomes `true` only after the hide completes. Use `IsAnimating()` to detect a running transition.
* **Hide is not removal.** The widget stays in the viewport. Use `HideAndRemoveFromParent()` to detach it.
* **Removal can be deferred.** `HideAndRemoveFromParent()` during an animation removes the widget after the hide completes. To keep the widget, call `ForceShowWidget`; `ShowWidget` returns `false` while the animation runs.
* **`WidgetHidden()` runs when the hide starts.** Put end-of-hide logic in a hidden callback or an `OnLimenAnimationFinished` handler.
* **`IsWidgetValid` does not assign your pointer.** Store the return value in a `UPROPERTY`.

## Next Steps
* [Architecture: Widget Lifecycle](limen-widgets-system-widget-lifecycle.md)
* [`ULimenWidget` API Reference](limen-widgets-api-ulimen-widget.md)
* [Player-Bound Widgets](limen-widgets-quickstart-player-bound-widgets.md)
