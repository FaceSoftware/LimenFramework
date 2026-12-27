# Graphic Settings Subsystem

## Prerequisites
- **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`, along with the plugins it requires.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenGraphicSettings", "LimenModularSettings", "Core", "CoreUObject", "Engine", "DeveloperSettings", "LimenCore" });
  ```
- **Required Setup:** Open **Project Settings** and find **Limen - Graphic Settings**. Enable the subsystem and add your setting classes. The class is declared with `Config="Limen"`, so the equivalent project file is `Config/DefaultLimen.ini`:
  ```ini
  [/Script/LimenGraphicSettings.LimenGraphicalSettingsDeveloperSettings]
  bUseSubsystem=True
  bEnableSavesInEditor=True
  +SettingsList=/Script/LimenGraphicSettings.LimenWindowModeSetting
  +SettingsList=/Script/LimenGraphicSettings.LimenResolutionSetting
  +SettingsList=/Script/LimenGraphicSettings.LimenVSyncSetting
  +SettingsList=/Script/LimenGraphicSettings.LimenMotionBlurSetting
  ```
  `CameraModifierClass` already has a default. Change it only to use your own modifier.

<!-- TODO: verify that the inherited properties are Config properties and that Project Settings writes them to DefaultLimen.ini -->

## Minimal C++ Integration

No C++ is required to create the settings. The example below finds the live subsystem and lists what it created.

### 1. Include the Required Headers
```cpp
#include "Subsystems/LimenGraphicalSettingsSubsystem.h"
#include "Settings/LimenSetting.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UObjectIterator.h"
```

### 2. Core Usage
```cpp
void ReportLimenGraphicSettings()
{
	for (TObjectIterator<ULimenGraphicalSettingsSubsystem> It; It; ++It)
	{
		ULimenGraphicalSettingsSubsystem* Subsystem = *It;

		for (ULimenSetting* Setting : Subsystem->GetItems<ULimenSetting>())
		{
			UE_LOG(LogTemp, Log, TEXT("Graphic setting: %s"), *Setting->GetDisplayName().ToString());
		}

		Subsystem->OnPlayerControllerChanged.AddLambda([](APlayerController* PlayerController)
		{
			UE_LOG(LogTemp, Log, TEXT("Graphic settings now follow %s"), *GetNameSafe(PlayerController));
		});
	}
}
```

`TObjectIterator` is used here because it works whatever the subsystem's lifetime type is. It returns the instances of every PIE session. In game code, use the accessor that matches the base class.

The lambda captures nothing, so it is safe to leave bound. Keep the `FDelegateHandle`, or use `AddUObject`, when a listener refers to an object.

<!-- TODO: verify the base subsystem type and replace the iterator with the typed accessor -->
<!-- TODO: verify that GetItems and GetDisplayName are public in LimenModularSettings -->

## Verification

* The log contains one `Loading setting:` line in `LogLimen` for each entry in `SettingsList`.
* The function above logs one display name per setting.
* In the editor, saved values survive a new PIE session only when `bEnableSavesInEditor` is `True`.
* After a player controller exists, `GetCameraModifier()` returns a non-null object.

<!-- TODO: verify that the base class saves and reloads values under the GraphicSettings save-data name -->

## Common Pitfalls

* **No subsystem at all:** Check `bUseSubsystem`.
* **An option is missing:** Its `SettingsList` entry is empty, or points to a class that was renamed, moved, or left out of the cooked build. The log shows an `ensure`, for example `Failed to load setting class`.
* **Assert when a player controller is assigned:** `CameraModifierClass` has a path that cannot be loaded.
* **Post-process settings do nothing:** No player controller with a camera manager has been assigned yet, or `CameraModifierClass` is empty.
* **Window mode, resolution, or monitor do nothing in PIE:** Those settings have `bApplySettingInEditor` set to `false` by default.
* **Settings that depend on each other:** Add every setting they look for. See [Lighting and Ray Tracing](limen-graphic-settings-system-lighting-and-ray-tracing.md) and [Display Settings](limen-graphic-settings-system-display-settings.md).
* **Blueprint class paths:** A Blueprint entry in the INI file needs the `_C` suffix.

## Next Steps
* [Architecture: Graphic Settings Subsystem](limen-graphic-settings-system-settings-subsystem.md)
* [`ULimenGraphicalSettingsSubsystem` API Reference](limen-graphic-settings-api-ulimen-graphical-settings-subsystem.md)
* [Post-Process Effects](limen-graphic-settings-quickstart-post-process-effects.md)
* [Display Settings](limen-graphic-settings-quickstart-display-settings.md)
