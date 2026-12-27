# Display Settings

## Prerequisites
- **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenGraphicSettings", "LimenModularSettings", "Core", "CoreUObject", "Engine" });
  ```
- **Required Setup:** Enable the subsystem as shown in [Graphic Settings Subsystem](limen-graphic-settings-quickstart-settings-subsystem.md) and add:
  ```ini
  +SettingsList=/Script/LimenGraphicSettings.LimenWindowModeSetting
  +SettingsList=/Script/LimenGraphicSettings.LimenResolutionSetting
  +SettingsList=/Script/LimenGraphicSettings.LimenDisplayMonitorSetting
  +SettingsList=/Script/LimenGraphicSettings.LimenVSyncSetting
  +SettingsList=/Script/LimenGraphicSettings.LimenFramesPerSecondLimitSetting
  +SettingsList=/Script/LimenGraphicSettings.LimenScreenPercentageSetting
  ```
  The resolution confirmation also needs a working `ULimenModalsSubsystem`.

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Subsystems/LimenGraphicalSettingsSubsystem.h"
#include "Settings/LimenResolutionSetting.h"
#include "Settings/LimenVSyncSetting.h"
#include "Settings/LimenFramesPerSecondLimitSetting.h"
#include "Settings/LimenScreenPercentageSetting.h"
#include "UObject/UObjectIterator.h"
```

### 2. Core Usage
```cpp
void ApplyLimenDisplayChoices()
{
	TObjectIterator<ULimenGraphicalSettingsSubsystem> It;
	if (!It) { return; }
	ULimenGraphicalSettingsSubsystem* Subsystem = *It;

	if (auto* Resolution = Subsystem->GetItem<ULimenResolutionSetting>(); Resolution && Resolution->CanEdit())
	{
		const FName Wanted(TEXT("1920x1080"));
		for (const FSelectionSettingEntry& Entry : Resolution->GetSettingValues())
		{
			if (Entry.Id == Wanted)
			{
				Resolution->SetNewValue(Entry.Id);
				Resolution->ApplySetting(true); // Opens the confirmation modal.
				break;
			}
		}
	}

	if (auto* VSync = Subsystem->GetItem<ULimenVSyncSetting>())
	{
		VSync->SetNewToggleValue(true);
		VSync->ApplySetting(true);
	}

	if (auto* FrameLimit = Subsystem->GetItem<ULimenFramesPerSecondLimitSetting>())
	{
		if (FrameLimit->SetNewValue(120.f))
		{
			FrameLimit->ApplySetting(true);
		}
	}

	if (auto* ScreenPercentage = Subsystem->GetItem<ULimenScreenPercentageSetting>())
	{
		if (ScreenPercentage->SetNewValue(75.f))
		{
			ScreenPercentage->ApplySetting(true);
		}
	}
}
```

<!-- TODO: verify that SetNewToggleValue and the selection overload of SetNewValue are public in LimenModularSettings -->

Window mode and monitor selections work the same way: pick an entry from `GetSettingValues()`, pass its `Id` to `SetNewValue`, then apply.

To test window mode, resolution, or monitor changes in the editor, enable them in a subclass or Blueprint child:

```cpp
// In the constructor of your subclass of ULimenWindowModeSetting.
#if WITH_EDITORONLY_DATA
	bApplySettingInEditor = true;
#endif
```

## Verification

* In a packaged or `-game` run, the window changes resolution and a modal counts down.
* Letting the countdown expire restores the previous resolution.
* `t.MaxFPS` reads `120` after the frame limit is applied.
* `r.ScreenPercentage` reads `75`.

## Common Pitfalls

* **Nothing happens in PIE:** `bApplySettingInEditor` is `false` by default for window mode, resolution, and monitor.
* **A low FPS value removes the limit:** Values below the lower bound of `FPSRange` (30 by default) mean unlimited.
* **Resolution list does not match the selected monitor:** The list comes from the RHI, which is not asked about a specific monitor.
* **Resolution cannot be edited:** The game is in Windowed Fullscreen.
* **Two confirmation modals:** Do not apply the resolution again while a confirmation is pending.
* **Monitor cannot be edited:** There is only one monitor, or `bAllowEditIfWindowed` is `false` and the game is windowed.
* **Resolution change crashes without a world:** The confirmation flow dereferences the world and game instance.
* **Screen percentage does not change:** Something set `r.ScreenPercentage` with a higher console-variable priority.

## Next Steps
* [Architecture: Display Settings](limen-graphic-settings-system-display-settings.md)
* [`ULimenResolutionSetting` API Reference](limen-graphic-settings-api-ulimen-resolution-setting.md)
* [Graphic Settings Subsystem](limen-graphic-settings-quickstart-settings-subsystem.md)
