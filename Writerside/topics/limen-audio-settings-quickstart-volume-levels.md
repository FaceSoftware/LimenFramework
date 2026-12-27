# Volume Levels

## Prerequisites
- **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`, along with the plugins it requires, including `FMODStudio`.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenAudioSettings", "LimenModularSettings", "Core", "CoreUObject", "Engine" });
  ```
- **Required Setup:** For FMOD, a bus in your FMOD Studio project (this example uses `bus:/Music`) with its bank built and loaded. For Unreal audio, a Sound Class asset and, optionally, a Sound Mix asset. With a Sound Mix, the Sound Class asset itself is not modified.

## Minimal C++ Integration

The example defines a music volume setting, then creates and applies one directly.

### 1. Include the Required Headers

`MusicVolumeSetting.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenVolumeLevelSetting.h"
#include "MusicVolumeSetting.generated.h"

UCLASS()
class UMusicVolumeSetting : public ULimenVolumeLevelSetting
{
	GENERATED_BODY()

public:
	UMusicVolumeSetting();
};
```

### 2. Core Usage

`MusicVolumeSetting.cpp`:

```cpp
#include "MusicVolumeSetting.h"

UMusicVolumeSetting::UMusicVolumeSetting()
{
	DevelopmentName = TEXT("setting_music_volume");
	DisplayName = NSLOCTEXT("MyGameAudio", "MusicVolume", "Music Volume");
	Category = NSLOCTEXT("MyGameAudio", "AudioCategory", "Audio");
	FmodBusName = TEXT("Music");
}
```

Applying a value without the subsystem:

```cpp
#include "MusicVolumeSetting.h"
#include "Templates/SubclassOf.h"

// Owner must belong to a world if the class uses a Sound Mix.
void ApplyMusicVolume(UObject* Owner, TSubclassOf<UMusicVolumeSetting> SettingClass, float Volume)
{
	UClass* Class = SettingClass ? SettingClass.Get() : UMusicVolumeSetting::StaticClass();
	UMusicVolumeSetting* Setting = NewObject<UMusicVolumeSetting>(Owner, Class);
	Setting->SetDefaults();      // Looks up the FMOD bus.
	Setting->SetDefaultValue();  // Starts at 1.0.

	const bool bAccepted = Setting->SetNewValue(Volume);
	Setting->ApplySetting(true);

	const float Applied = Setting->GetAppliedValue();
	UE_LOG(LogTemp, Log, TEXT("Music volume: accepted=%d applied=%.2f"), bAccepted ? 1 : 0, Applied);
}
```

This direct path does not save the value. For a persisted option, add `UMusicVolumeSetting` to `SettingsList` as described in the [subsystem Quick Start](limen-audio-settings-quickstart-settings-subsystem.md), and change the object that the subsystem owns.

To drive Unreal audio as well, make a Blueprint child of `UMusicVolumeSetting`. In its class defaults, assign `SoundClass`, and assign `SoundMix` to apply the value through a mix. Pass that Blueprint class to `ApplyMusicVolume`.

## Verification

* Call `ApplyMusicVolume(this, UMusicVolumeSetting::StaticClass(), 0.25f)` while FMOD music plays. The music gets quieter, and the log reports `applied=0.25`.
* If the bus path is wrong, the log contains `Failed to get Bus (name: 'bus:/Music')!`.
* With a Sound Class and no Sound Mix, the class's `Properties.Volume` equals the applied value.
* With a Sound Class and a Sound Mix, sounds in that class get quieter while the asset's `Properties.Volume` stays unchanged.

## Common Pitfalls

* **Skipping `SetDefaults()` on a setting you create yourself:** The bus is never looked up, and FMOD is not affected.
* **Applying too early:** Without the FMOD runtime or the bank at `SetDefaults()` time, FMOD stays unaffected. A missing runtime produces no log. Run `SetDefaults()` again once audio is ready.
* **Writing `Master` for the master bus:** It becomes `bus:/Master`, which is a different path. The master bus is `bus:/`, the default.
* **Leaving the default bus name on a Sound Class slider:** It also changes the FMOD master bus. Set `FmodBusName` to an empty string.
* **Running with `-nosound`:** There is no FMOD runtime. The value is still stored, and a Sound Class without a Sound Mix is still updated.
* **Assigning only `SoundMix`:** It is ignored unless `SoundClass` is also set.
* **Using an outer with no world:** With a Sound Mix, the Unreal write is skipped without a log.
* **Popping the mix once:** Every apply pushes it again, and the setting never pops it.

## Next Steps
* [Architecture: Volume Levels](limen-audio-settings-system-volume-levels.md)
* [Audio Settings Subsystem](limen-audio-settings-quickstart-settings-subsystem.md)
* [`ULimenVolumeLevelSetting` API Reference](limen-audio-settings-api-ulimen-volume-level-setting.md)
