# Display Widgets

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:**
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "UMG", "Slate", "SlateCore", "LimenWidgets"
  });
  ```
- **Required Setup:** A Widget Blueprint derived from the class below, containing a `ULimenTextLabel` named `AmmoLabel` and a `ULimenCrosshair` named `Crosshair`. Set the fonts and crosshair parameters in the designer.

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
// Declares a Slate type that the label header uses.
#include "Widgets/Text/STextBlock.h"
#include "UMG/LimenTextLabel.h"
#include "UMG/LimenCrosshair.h"
```

### 2. Core Usage

```cpp
// MyAimWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MyAimWidget.generated.h"

class ULimenTextLabel;
class ULimenCrosshair;

UCLASS()
class UMyAimWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetAmmo(int32 Ammo);
	void SetAiming(bool bIsAiming);

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<ULimenTextLabel> AmmoLabel;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<ULimenCrosshair> Crosshair;
};
```

```cpp
// MyAimWidget.cpp
#include "MyAimWidget.h"

#include "Widgets/Text/STextBlock.h"
#include "UMG/LimenTextLabel.h"
#include "UMG/LimenCrosshair.h"

void UMyAimWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	AmmoLabel->SetLabelTitle(NSLOCTEXT("Hud", "Ammo", "Ammo"));
}

void UMyAimWidget::SetAmmo(const int32 Ammo)
{
	AmmoLabel->SetLabelValue(FText::AsNumber(Ammo));
}

void UMyAimWidget::SetAiming(const bool bIsAiming)
{
	Crosshair->SetVisibility(bIsAiming ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}
```

### Draggable content

`ULimenDraggableWidget` needs no code. Add it in the designer, keep **Widget Type** on `Brush`, and set **Widget Brush**. The widget hosting it must receive mouse input.

## Verification

1. Show the widget and call `SetAmmo(12)`. The label reads `Ammo` and `12`.
2. Call `SetAiming(true)`. The crosshair appears at the configured size.
3. If you added a draggable widget, hold the left button on it and move the mouse. It follows the cursor.

## Common Pitfalls

* **The crosshair needs its desired size.** In a slot that stretches it, the arms move to the edges and the gap grows. Use auto size or a `CrosshairLength` square.
* **Crosshair changes require a rebuild**, because there are no runtime setters.
* **`ULimenLabel` setters are C++ only.** Use `ULimenTextLabel` if Blueprint must update the title and value text.
* **`ULimenCenteredScrollBox` is empty.** Use `UScrollBox`.

## Next Steps
* [Architecture: Display Widgets](limen-widgets-system-display-widgets.md)
* [`ULimenTextLabel` API Reference](limen-widgets-api-ulimen-text-label.md)
* [`ULimenCrosshair` API Reference](limen-widgets-api-ulimen-crosshair.md)
* [Module Overview](limen-widgets-overview.md)
