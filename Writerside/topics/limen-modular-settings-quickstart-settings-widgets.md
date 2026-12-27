# Settings Widgets

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "UMG", "Slate", "SlateCore", "LimenWidgets", "LimenModularSettings", "LimenStorage" });
  ```
- **Required Setup:** A working [settings subsystem](limen-modular-settings-quickstart-settings-subsystem.md) with at least one value setting and one selection setting.

## Minimal C++ Integration

You write one C++ entry class per kind of control, create a Widget Blueprint for the layout of each, and let `ULimenSettingsListWidget` build the menu.

### 1. Include the Required Headers
```cpp
#include "Settings/LimenSelectionSetting.h"
#include "Settings/LimenValueSetting.h"
#include "UMG/LimenComboBoxSettingEntry.h"
#include "UMG/LimenModularSettingsListWidget.h"
```

Include the two setting headers before the list widget header. It only forward-declares the setting classes that its inline getters use.

### 2. Core Usage

`MySettingEntries.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "Settings/LimenValueSetting.h"
#include "UMG/LimenComboBoxSettingEntry.h"
#include "UMG/LimenModularSettingsListWidget.h"
#include "MySettingEntries.generated.h"

class USlider;

UCLASS(Abstract)
class UMySelectionEntry : public ULimenSelectionSettingWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void SettingBound(const ULimenSetting* Setting) override;
	virtual void SettingUpdated(const ULimenSetting* Setting) override;
	virtual void SettingEditableStateChanged(const ULimenSetting* Setting) override;
	virtual void SettingPossibleValuesUpdated(const ULimenSetting* Setting) override;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<ULimenComboBoxSettingEntry> ComboBox;

private:
	UFUNCTION()
	void HandleSelectionChanged(const FSelectionSettingEntry& SelectedItem, ESelectInfo::Type SelectionType);
};

UCLASS(Abstract)
class UMyValueEntry : public ULimenValueSettingWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void SettingBound(const ULimenSetting* Setting) override;
	virtual void SettingUpdated(const ULimenSetting* Setting) override;
	virtual void SettingEditableStateChanged(const ULimenSetting* Setting) override;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<USlider> Slider;

private:
	UFUNCTION()
	void HandleSliderChanged(float NewValue);
};
```

`MySettingEntries.cpp`:

```cpp
#include "MySettingEntries.h"

#include "Components/Slider.h"

// Selection entry

void UMySelectionEntry::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ComboBox->OnSelectionChanged.AddDynamic(this, &ThisClass::HandleSelectionChanged);
}

void UMySelectionEntry::SettingBound(const ULimenSetting* Setting)
{
	SettingPossibleValuesUpdated(Setting);
	SettingEditableStateChanged(Setting);
}

void UMySelectionEntry::SettingPossibleValuesUpdated(const ULimenSetting* Setting)
{
	const ULimenSelectionSetting* Selection = GetSelectionSetting();
	if (!Selection) { return; }

	ComboBox->ClearOptions();
	for (const FSelectionSettingEntry& Entry : Selection->GetSettingValues())
	{
		ComboBox->AddOption(Entry);
	}

	SettingUpdated(Setting);
}

void UMySelectionEntry::SettingUpdated(const ULimenSetting* Setting)
{
	if (const ULimenSelectionSetting* Selection = GetSelectionSetting())
	{
		ComboBox->SetSelectedOption(Selection->GetCurrentValue().Id);
	}
}

void UMySelectionEntry::SettingEditableStateChanged(const ULimenSetting* Setting)
{
	if (const ULimenSelectionSetting* Selection = GetSelectionSetting())
	{
		ComboBox->SetIsEnabled(Selection->CanEdit());
	}
}

void UMySelectionEntry::HandleSelectionChanged(const FSelectionSettingEntry& SelectedItem, ESelectInfo::Type SelectionType)
{
	// Direct means the selection was set from code.
	if (SelectionType == ESelectInfo::Direct) { return; }

	ULimenSelectionSetting* Selection = GetSelectionSetting();
	if (Selection && Selection->SetNewValue(SelectedItem))
	{
		Selection->ApplySetting(true);
	}
}

// Value entry

void UMyValueEntry::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Slider->OnValueChanged.AddDynamic(this, &ThisClass::HandleSliderChanged);
}

void UMyValueEntry::SettingBound(const ULimenSetting* Setting)
{
	const ULimenValueSetting* Value = GetValueSetting();
	if (!Value) { return; }

	const TArray<float>& Range = Value->GetSettingValues();
	if (Range.Num() == 2)
	{
		Slider->SetMinValue(Range[0]);
		Slider->SetMaxValue(Range[1]);
		Slider->SetStepSize(Value->GetMinValuePerChange());
	}

	SettingUpdated(Setting);
	SettingEditableStateChanged(Setting);
}

void UMyValueEntry::SettingUpdated(const ULimenSetting* Setting)
{
	if (const ULimenValueSetting* Value = GetValueSetting())
	{
		Slider->SetValue(Value->GetCurrentValue());
	}
}

void UMyValueEntry::SettingEditableStateChanged(const ULimenSetting* Setting)
{
	if (const ULimenValueSetting* Value = GetValueSetting())
	{
		Slider->SetIsEnabled(Value->CanEdit());
	}
}

void UMyValueEntry::HandleSliderChanged(const float NewValue)
{
	ULimenValueSetting* Value = GetValueSetting();
	if (Value && Value->SetNewValue(NewValue))
	{
		// Each apply saves. Move this to a confirm action if that is too frequent.
		Value->ApplySetting(true);
	}
}
```

### 3. Assemble the menu in the editor

1. Create `WBP_SelectionEntry` with parent `MySelectionEntry`. Add a **Limen Combo Box Setting Entry** named `ComboBox`.
2. Create `WBP_ValueEntry` with parent `MyValueEntry`. Add a **Slider** named `Slider`.
3. Create `WBP_SettingsMenu`, a normal User Widget, and drop a **Limen Settings List Widget** into it.
4. On the list widget set:
   * **Modular Settings Subsystem** to `MySettingsSubsystem`, the exact concrete class.
   * **Setting Widget Classes**: `LimenValueSetting` to `WBP_ValueEntry`, and `LimenSelectionSetting` to `WBP_SelectionEntry`.
   * **Category Font**, and the other category style properties as you like.

Toggle settings are selection settings, so the second mapping covers them.

### 4. Show the menu

Create the menu from a local player controller, after it has begun play:

```cpp
#include "Blueprint/UserWidget.h"

void ShowSettingsMenu(APlayerController* PlayerController, TSubclassOf<UUserWidget> MenuClass)
{
	if (!PlayerController || !PlayerController->IsLocalController()) { return; }

	if (UUserWidget* Menu = CreateWidget<UUserWidget>(PlayerController, MenuClass))
	{
		Menu->AddToViewport();
	}
}
```

Pass `WBP_SettingsMenu` as `MenuClass`.

## Verification

* The menu shows one heading per category, in alphabetical order, with an entry for each mapped setting.
* Each control shows the current value of its setting.
* Changing a control writes `Applying setting ...` to the log.
* Calling `ResetAllToDefault()` on the subsystem while the menu is open moves the controls back to the defaults.
* Up and Down move between entries and wrap around.

## Common Pitfalls

* **Empty list in the designer:** Expected. There is no local player or subsystem there.
* **Empty list at runtime:** `ModularSettingsSubsystem` is unset, is not the exact class of a live subsystem, or `SettingWidgetClasses` has no matching key.
* **New settings are missing:** The list is built only when its widget is rebuilt.
* **Headings are invisible:** Set **Category Font**.
* **Self-bound entry stays empty:** Set both `BoundSettingClass` and `BoundSettingSubsystem`, and check that the setting is registered. Nothing is logged when the lookup fails.
* **Selection applies when the menu opens:** Ignore `ESelectInfo::Direct` in your selection handler.

## Next Steps
* [Architecture: Settings Widgets](limen-modular-settings-system-settings-widgets.md)
* [`ULimenSettingsListWidget` API Reference](limen-modular-settings-api-ulimen-settings-list-widget.md)
* [Settings Subsystem](limen-modular-settings-quickstart-settings-subsystem.md)
* [Setting Types](limen-modular-settings-quickstart-setting-types.md)
