# Audio Settings Subsystem

## Prerequisites
- **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`, along with the plugins it requires, including `FMODStudio`.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenAudioSettings", "LimenModularSettings", "Core", "CoreUObject", "Engine", "DeveloperSettings" });
  ```
- **Required Setup:** Open **Project Settings** and find **Limen - Audio Settings**. Enable the subsystem and add your setting classes. The class is declared with `Config="Limen"`, so the equivalent project file is `Config/DefaultLimen.ini`:
  ```ini
  [/Script/LimenAudioSettings.LimenAudioDeveloperSettings]
  bUseSubsystem=True
  bEnableSavesInEditor=True
  +SettingsList=/Script/LimenAudioSettings.LimenDynamicAudioRangeCompressionSetting
  +SettingsList=/Game/Audio/Settings/BP_MasterVolume.BP_MasterVolume_C
  ```
  `BP_MasterVolume` is an example name for a Blueprint child of `ULimenVolumeLevelSetting` that you create.

<!-- TODO: verify that the inherited properties are Config properties and that Project Settings writes them to DefaultLimen.ini -->

## Minimal C++ Integration

No C++ is required to create the settings. The example below checks the configuration and reports the live subsystem.

### 1. Include the Required Headers
```cpp
#include "Developer/LimenAudioDeveloperSettings.h"
#include "Subsystems/LimenAudioSettingsSubsystem.h"
#include "UObject/UObjectIterator.h"
```

### 2. Core Usage
```cpp
void CheckLimenAudioSettings()
{
	const ULimenAudioDeveloperSettings* Config = GetDefault<ULimenAudioDeveloperSettings>();
	UE_LOG(LogTemp, Log, TEXT("Audio settings subsystem enabled: %d"), Config->bUseSubsystem ? 1 : 0);

	// The subsystem skips an entry that has a path but cannot be loaded.
	int32 Index = 0;
	for (const auto& SettingClass : Config->SettingsList)
	{
		if (!SettingClass.IsNull() && !SettingClass.LoadSynchronous())
		{
			UE_LOG(LogTemp, Error, TEXT("SettingsList entry %d does not resolve to a class"), Index);
		}
		++Index;
	}

	for (TObjectIterator<ULimenAudioSettingsSubsystem> It; It; ++It)
	{
		UE_LOG(LogTemp, Log, TEXT("Audio settings subsystem: %s"), *It->GetPathName());
	}
}
```

`TObjectIterator` is used here because it works whatever the subsystem's lifetime type is. It is a diagnostic tool and returns the instances of every PIE session. In game code, use the accessor that matches the base class.

<!-- TODO: verify the base subsystem type and replace the iterator with the typed accessor, and document how to look up one setting object -->

The check also works with `bUseSubsystem=False`. When the subsystem is enabled, it logs its own `Failed to load setting class` error for each broken entry as it builds the list.

## Verification

* With `bUseSubsystem=True`, the function logs one subsystem path per running instance.
* With `bUseSubsystem=False`, it logs no subsystem path.
* A broken `SettingsList` entry produces an error, and the subsystem and the remaining settings are still created.
* In the editor, saved values survive a new PIE session only when `bEnableSavesInEditor` is `True`.

<!-- TODO: verify that the base class saves and reloads values under the AudioSettings save-data name -->

## Common Pitfalls

* **No subsystem at all:** Check `bUseSubsystem`.
* **One option is missing:** A `SettingsList` entry points to a class that was renamed, moved, or left out of the cooked build. Search the log for `Failed to load setting class`.
* **Nothing is saved in PIE:** Check `bEnableSavesInEditor`.
* **Blueprint class paths:** A Blueprint entry in the INI file needs the `_C` suffix.
* **Shared setting identity:** `ULimenVolumeLevelSetting` uses `setting_` as its default `DevelopmentName`. Give each child class a unique name.

<!-- TODO: verify that DevelopmentName is the key the base class uses to save and find settings -->

## Next Steps
* [Architecture: Audio Settings Subsystem](limen-audio-settings-system-settings-subsystem.md)
* [Volume Levels](limen-audio-settings-quickstart-volume-levels.md)
* [Dynamic Range Compression](limen-audio-settings-quickstart-dynamic-range-compression.md)
* [`ULimenAudioSettingsSubsystem` API Reference](limen-audio-settings-api-ulimen-audio-settings-subsystem.md)
