# Dynamic Range Compression

## Prerequisites
- **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`, along with the plugins it requires, including `FMODStudio`.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenAudioSettings", "LimenModularSettings", "Core", "CoreUObject", "Engine" });
  ```
- **Required Setup:** In FMOD Studio:
  1. Create a global parameter named `PA_DynamicRangeCompression` with a range that covers `0` to `1`. It must be writable: neither read-only nor automatic.
  2. Connect it to the effect that should change in Night Mode.
  3. Build the banks and load them in the game.

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Settings/LimenDynamicAudioRangeCompressionSetting.h"
```

### 2. Core Usage
```cpp
void SetNightMode(UObject* Owner, bool bNightMode)
{
	ULimenDynamicAudioRangeCompressionSetting* Setting = NewObject<ULimenDynamicAudioRangeCompressionSetting>(Owner);
	Setting->SetDefaults();
	Setting->SetDefaultValue();  // Starts at Normal.

	const bool bAccepted = Setting->SetNewValue(FName(bNightMode ? TEXT("1") : TEXT("0")));
	Setting->ApplySetting(true);

	UE_LOG(LogTemp, Log, TEXT("Audio range: accepted=%d applied=%s"), bAccepted ? 1 : 0, *Setting->GetAppliedValue().Id.ToString());
}
```

This direct path does not save the choice. For a persisted option, add the class to `SettingsList` as described in the [subsystem Quick Start](limen-audio-settings-quickstart-settings-subsystem.md), and change the object that the subsystem owns.

## Verification

* Call `SetNightMode(this, true)`. The log reports `applied=1`.
* Connect FMOD Studio with Live Update and check that `PA_DynamicRangeCompression` reads `1`.
* The log value only shows what the setting stored. It does not prove that FMOD received it.

## Common Pitfalls

* **Missing or misnamed parameter:** The setting still reports the new choice.
* **Local instead of global parameter:** The write does not reach it.
* **Applying before FMOD is ready, or with `-nosound`:** The write is skipped without a log from this module. Apply again once audio is ready.
* **Renaming an entry ID in a child class:** Update `NormalOptionDisplayId` or `LowOptionDisplayId` to match, or the value is parsed from the ID itself.
* **Non-numeric IDs that match neither member:** They are sent as `0`.

## Next Steps
* [Architecture: Dynamic Range Compression](limen-audio-settings-system-dynamic-range-compression.md)
* [Audio Settings Subsystem](limen-audio-settings-quickstart-settings-subsystem.md)
* [`ULimenDynamicAudioRangeCompressionSetting` API Reference](limen-audio-settings-api-ulimen-dynamic-audio-range-compression-setting.md)
