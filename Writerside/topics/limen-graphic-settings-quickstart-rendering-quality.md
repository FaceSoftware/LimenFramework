# Rendering Quality

## Prerequisites
- **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenGraphicSettings", "LimenModularSettings", "Core", "CoreUObject", "Engine", "LimenCore" });
  ```
- **Required Setup:** Enable the subsystem as shown in [Graphic Settings Subsystem](limen-graphic-settings-quickstart-settings-subsystem.md) and add:
  ```ini
  +SettingsList=/Script/LimenGraphicSettings.LimenOverallQualitySetting
  +SettingsList=/Script/LimenGraphicSettings.LimenAntiAliasingSetting
  ```

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Subsystems/LimenGraphicalSettingsSubsystem.h"
#include "Settings/LimenOverallQualitySetting.h"
#include "Settings/LimenAntiAliasingSetting.h"
#include "UObject/UObjectIterator.h"
```

### 2. Core Usage
```cpp
void ApplyLimenQualityChoices()
{
	TObjectIterator<ULimenGraphicalSettingsSubsystem> It;
	if (!It) { return; }
	ULimenGraphicalSettingsSubsystem* Subsystem = *It;

	// Default order: Low, Medium, High, Epic.
	if (auto* Quality = Subsystem->GetItem<ULimenOverallQualitySetting>())
	{
		const TArray<FSelectionSettingEntry>& Entries = Quality->GetSettingValues();
		if (Entries.IsValidIndex(3))
		{
			Quality->SetNewValue(Entries[3].Id);
			Quality->ApplySetting(true);
		}
	}

	if (auto* AntiAliasing = Subsystem->GetItem<ULimenAntiAliasingSetting>())
	{
		for (const FSelectionSettingEntry& Entry : AntiAliasing->GetSettingValues())
		{
			UE_LOG(LogTemp, Log, TEXT("Anti-aliasing option: %s"), *Entry.SettingEntryDisplayText.ToString());
		}
	}
}
```

<!-- TODO: verify that the selection overload of SetNewValue is public in LimenModularSettings -->

### 3. Expose the Cinematic preset

Set `bUseCinematicQualityLevel` in a subclass or Blueprint child. `SetDefaults()` then adds the entry:

```cpp
// MyOverallQualitySetting.h
#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenOverallQualitySetting.h"
#include "MyOverallQualitySetting.generated.h"

UCLASS()
class UMyOverallQualitySetting : public ULimenOverallQualitySetting
{
	GENERATED_BODY()

public:
	UMyOverallQualitySetting()
	{
		bUseCinematicQualityLevel = true;
	}
};
```

List the subclass in `SettingsList` instead of `LimenOverallQualitySetting`.

## Verification

* The `sg.*` scalability console variables show the selected preset. `sg.ResolutionQuality` keeps its previous value.
* The anti-aliasing log lists TSR, TAA, FXAA, and Disabled, plus MSAA with forward shading.
* `r.AntiAliasingMethod` matches the selected method.

## Common Pitfalls

* **Restart prompt:** It appears for user requests when `r.DiscardUnusedQuality` is enabled. Accepting it quits the game in editor builds.
* **Quality change seems partial:** Variables already set by the anti-aliasing setting can ignore later scalability writes.
* **MSAA missing:** Forward shading is off.
* **Applying in PIE changes your editor viewport quality:** The overall quality setting has no editor opt-out.
* **Assert on apply:** A preset `Id` or console entry no longer matches the selected identifier.

## Next Steps
* [Architecture: Rendering Quality](limen-graphic-settings-system-rendering-quality.md)
* [`ULimenOverallQualitySetting` API Reference](limen-graphic-settings-api-ulimen-overall-quality-setting.md)
* [Lighting and Ray Tracing](limen-graphic-settings-quickstart-lighting-and-ray-tracing.md)
