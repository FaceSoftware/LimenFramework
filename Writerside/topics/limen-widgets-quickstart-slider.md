# Slider

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:**
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "UMG", "Slate", "SlateCore", "LimenWidgets"
  });
  ```
- **Required Setup:** A Widget Blueprint derived from the class below, containing a `ULimenSlider` named `VolumeSlider`.

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "UMG/LimenSlider.h"
```

### 2. Core Usage

```cpp
// MyVolumeWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UMG/LimenSlider.h"
#include "MyVolumeWidget.generated.h"

UCLASS()
class UMyVolumeWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<ULimenSlider> VolumeSlider;

	UFUNCTION()
	void HandleVolumeChanged(ELimenSliderInput InputType, float NewValue);
};
```

```cpp
// MyVolumeWidget.cpp
#include "MyVolumeWidget.h"

void UMyVolumeWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Values set before the Slate widget is built are used to construct it.
	VolumeSlider->SetValueRange(FFloatRange(0.f, 100.f));
	VolumeSlider->SetDecimalDigitsCount(0);
	VolumeSlider->SetUserCanEditValue(true);
	VolumeSlider->SetValue(50.f);

	VolumeSlider->OnNewValueSet.AddDynamic(this, &ThisClass::HandleVolumeChanged);
}

void UMyVolumeWidget::HandleVolumeChanged(ELimenSliderInput InputType, float NewValue)
{
	UE_LOG(LogTemp, Log, TEXT("Volume %.0f (input %d)"), NewValue, static_cast<int32>(InputType));
}
```

## Verification

1. Show the widget. The bar is half filled and the text reads `50`.
2. Click or drag on the bar. The fill follows the cursor and the new value is logged once per frame of change.
3. Type `75` in the text box and press Enter. The value is logged and the bar updates.

Arrow-key and D-pad stepping also needs **Can Receive Focus** enabled and focus on the slider. These changes are reported as `Keyboard`.

## Common Pitfalls

* **The slider is read-only by default.** `bUserCanEditValue` is `false` until you enable it with the property or `SetUserCanEditValue`.
* **`SetValue` does not fire `OnNewValueSet`.** Apply the value to your own system when you set it from code.
* **Do not call `GetValue()` or `GetStepSize()` before construction.** They assert.
* **Smooth interpolation is inactive on editable sliders.** Use it for read-only meters.
* **Set `BlinkSpeed`** before using `SetBlinkState`. The default `0` toggles continuously.
* **`SetValueRange` ignores open ranges.** Both bounds are required.

## Next Steps
* [Architecture: Slider](limen-widgets-system-slider.md)
* [`ULimenSlider` API Reference](limen-widgets-api-ulimen-slider.md)
* [Buttons and Tabs](limen-widgets-quickstart-buttons-and-tabs.md)
