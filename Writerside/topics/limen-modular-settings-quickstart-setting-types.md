# Setting Types

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenModularSettings", "LimenStorage" });
  ```
- **Required Setup:** None for the classes themselves. To create, save, and load them, continue with the [Settings Subsystem](limen-modular-settings-quickstart-settings-subsystem.md).

## Minimal C++ Integration

This example defines one setting of each kind:

* A frame rate limit (`ULimenValueSetting`).
* A shadow quality preset (`ULimenSelectionSetting`).
* A VSync switch (`ULimenToggleSetting`).

### 1. Include the Required Headers
```cpp
#include "Settings/LimenSelectionSetting.h"
#include "Settings/LimenValueSetting.h"
```

### 2. Core Usage

`MySettings.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "Settings/LimenValueSetting.h"
#include "MySettings.generated.h"

UCLASS()
class UMyFrameRateLimitSetting : public ULimenValueSetting
{
	GENERATED_BODY()

public:
	UMyFrameRateLimitSetting();

protected:
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
};

UCLASS()
class UMyShadowQualitySetting : public ULimenSelectionSetting
{
	GENERATED_BODY()

public:
	UMyShadowQualitySetting();
	virtual void SetDefaults() override;

protected:
	virtual void ApplySettingImplementation(const bool bUserRequest) override;

private:
	TMap<FName, Limen::ModularSettings::FConsoleSettingPtr> Presets;
};

UCLASS()
class UMyVSyncSetting : public ULimenToggleSetting
{
	GENERATED_BODY()

public:
	UMyVSyncSetting();

protected:
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
};
```

`MySettings.cpp`:

```cpp
#include "MySettings.h"

#define LOCTEXT_NAMESPACE "MySettings"

// Frame rate limit

UMyFrameRateLimitSetting::UMyFrameRateLimitSetting()
{
	DevelopmentName = TEXT("setting_frame_rate_limit");
	DisplayName = LOCTEXT("FrameRateName", "Frame Rate Limit");
	Description = LOCTEXT("FrameRateDescription", "Maximum frames per second.");
	Category = LOCTEXT("GraphicsCategory", "Graphics");

	ValueRange = { 30.f, 240.f };
	DefaultSettingValue = 60.f;
	DecimalsDisplayed = 0;
}

void UMyFrameRateLimitSetting::ApplySettingImplementation(const bool bUserRequest)
{
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(GetCurrentValue(), ConsoleVariableUserSettingFlag);
	}
}

// Shadow quality

UMyShadowQualitySetting::UMyShadowQualitySetting()
{
	DevelopmentName = TEXT("setting_shadow_quality");
	DisplayName = LOCTEXT("ShadowName", "Shadow Quality");
	Description = LOCTEXT("ShadowDescription", "Quality of dynamic shadows.");
	Category = LOCTEXT("GraphicsCategory", "Graphics");

	// Build ids from FName so that they do not change with the language.
	FSelectionSettingEntry Low(FName(TEXT("shadow_low")));
	Low.SettingEntryDisplayText = LOCTEXT("ShadowLow", "Low");

	FSelectionSettingEntry High(FName(TEXT("shadow_high")));
	High.SettingEntryDisplayText = LOCTEXT("ShadowHigh", "High");

	PossibleSelections = { Low, High };
	DefaultSelectionId = High.Id;
}

void UMyShadowQualitySetting::SetDefaults()
{
	Super::SetDefaults();

	auto Low = Limen::ModularSettings::MakeConsoleSetting<int32>(TEXT("Low"));
	Low->AddCVar(TEXT("r.ShadowQuality"), 2);
	Presets.Add(FName(TEXT("shadow_low")), Limen::ModularSettings::FConsoleSettingPtr(Low));

	auto High = Limen::ModularSettings::MakeConsoleSetting<int32>(TEXT("High"));
	High->AddCVar(TEXT("r.ShadowQuality"), 5);
	Presets.Add(FName(TEXT("shadow_high")), Limen::ModularSettings::FConsoleSettingPtr(High));
}

void UMyShadowQualitySetting::ApplySettingImplementation(const bool bUserRequest)
{
	if (const Limen::ModularSettings::FConsoleSettingPtr* Preset = Presets.Find(GetCurrentValue().Id))
	{
		(*Preset)->ApplyCVars();
	}
}

// VSync

UMyVSyncSetting::UMyVSyncSetting()
{
	DevelopmentName = TEXT("setting_vsync");
	DisplayName = LOCTEXT("VSyncName", "VSync");
	Description = LOCTEXT("VSyncDescription", "Synchronizes frames with the display.");
	Category = LOCTEXT("GraphicsCategory", "Graphics");

	DefaultSelectionId = DisabledEntry.Id;
}

void UMyVSyncSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Read the current value. IsEnabled() still reports the previously applied one here.
	const bool bEnabled = UnFormatSetting(GetCurrentValue());

	if (IConsoleVariable* VSync = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync")))
	{
		VSync->Set(bEnabled ? 1 : 0, ConsoleVariableUserSettingFlag);
	}
}

#undef LOCTEXT_NAMESPACE
```

### 3. Change a value

Editing and applying are two steps:

```cpp
void SetFrameRateLimit(UMyFrameRateLimitSetting* Setting, const float NewLimit)
{
	if (Setting && Setting->SetNewValue(NewLimit))
	{
		Setting->ApplySetting(true);
	}
}
```

The other two kinds work the same way:

* `ShadowQuality->SetNewValue(FName(TEXT("shadow_low")))`, followed by `ApplySetting(true)`.
* `VSync->SetNewToggleValue(true)`, followed by `ApplySetting(true)`.

Get the instances from the subsystem as shown in the [Settings Subsystem Quick Start](limen-modular-settings-quickstart-settings-subsystem.md).

## Verification

Once a subsystem has created the settings:

* The log contains `Initialized setting setting_frame_rate_limit`, and `Applying setting ...` each time a setting is applied.
* Typing `t.MaxFPS`, `r.ShadowQuality`, or `r.VSync` in the console shows the applied value. A console variable that was already set with a higher priority keeps its value.
* After `SetNewValue`, `IsApplied()` is `false` and `GetAppliedValue()` is unchanged. After `ApplySetting`, `IsApplied()` is `true`.
* After a restart with saving active, the saved values are validated, restored, and applied by the base classes. No extra code is needed.

## Common Pitfalls

* **Fatal error at startup:** A class in the settings list does not implement `ApplySettingImplementation`. This includes direct Blueprint children of `ULimenValueSetting` and `ULimenSelectionSetting`.
* **Saved value is shown but not in effect:** `CanEdit()` returned `false` while loading. The value is restored but not applied. Call `ApplySetting()` when the setting becomes editable.
* **`SetNewValue` always fails for a number:** `ValueRange` must have exactly two finite elements, minimum first.
* **Empty option label:** `GetCurrentValue()` returns only the `Id`. Look up the text in `GetSettingValues()`.
* **Stale value while applying:** Use `GetCurrentValue()` inside `ApplySettingImplementation`.
* **Saved selection lost after an update:** Ids built from text change when the source text is reworded. Never pass a translated `FString` to build one. Use the `FName` constructor, as above.
* **Saved values collide or disappear:** Give each class a unique `DevelopmentName` and do not rename it after release.

<!-- TODO: verify that DevelopmentName is the key LimenStorage uses to save and restore items; LimenStorage is outside this module -->

## Next Steps
* [Architecture: Setting Types](limen-modular-settings-system-setting-types.md)
* [`ULimenSetting` API Reference](limen-modular-settings-api-ulimen-setting.md)
* [Settings Subsystem](limen-modular-settings-quickstart-settings-subsystem.md)
* [Settings Widgets](limen-modular-settings-quickstart-settings-widgets.md)
