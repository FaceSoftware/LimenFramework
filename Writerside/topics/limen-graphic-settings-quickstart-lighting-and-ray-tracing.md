# Lighting and Ray Tracing

## Prerequisites
- **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenGraphicSettings", "LimenModularSettings", "Core", "CoreUObject", "Engine", "LimenCore" });
  ```
- **Required Setup:** Enable the subsystem as shown in [Graphic Settings Subsystem](limen-graphic-settings-quickstart-settings-subsystem.md) and add:
  ```ini
  +SettingsList=/Script/LimenGraphicSettings.LimenGlobalIlluminationSetting
  +SettingsList=/Script/LimenGraphicSettings.LimenRayTracingSetting
  +SettingsList=/Script/LimenGraphicSettings.LimenHardwareRayTracingSetting
  +SettingsList=/Script/LimenGraphicSettings.LimenRayTracedShadowsSetting
  ```
  Enable ray tracing support in your project's rendering settings if you want the hardware options.

<warning>

Selecting a global illumination method other than Lumen while `LimenHardwareRayTracingSetting` is listed can assert. Leave that setting out if you offer Screen-Space or Disabled. See the [system page](limen-graphic-settings-system-lighting-and-ray-tracing.md).

</warning>

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Subsystems/LimenGraphicalSettingsSubsystem.h"
#include "Settings/LimenGlobalIlluminationSetting.h"
#include "Settings/LimenRayTracingSetting.h"
#include "UObject/UObjectIterator.h"
```

### 2. Core Usage
```cpp
void ApplyLimenLightingChoices()
{
	TObjectIterator<ULimenGraphicalSettingsSubsystem> It;
	if (!It) { return; }
	ULimenGraphicalSettingsSubsystem* Subsystem = *It;

	// Default order: Lumen, Screen-Space, Disabled.
	if (auto* GlobalIllumination = Subsystem->GetItem<ULimenGlobalIlluminationSetting>())
	{
		const TArray<FSelectionSettingEntry>& Entries = GlobalIllumination->GetSettingValues();
		if (Entries.IsValidIndex(0))
		{
			GlobalIllumination->SetNewValue(Entries[0].Id);
			GlobalIllumination->ApplySetting(true);
		}
	}

	if (auto* RayTracing = Subsystem->GetItem<ULimenRayTracingSetting>(); RayTracing && RayTracing->CanEdit())
	{
		RayTracing->SetNewToggleValue(true);
		RayTracing->ApplySetting(true); // Also updates Lumen tracing and shadows.
	}
}
```

<!-- TODO: verify that SetNewToggleValue and the selection overload of SetNewValue are public in LimenModularSettings -->

## Verification

* `r.RayTracing` reads the selected state, subject to the engine allowing a runtime change.
* With the other two settings listed, `r.Lumen.HardwareRayTracing` and `r.MegaLights.Allowed` follow the choices.
* Switching global illumination changes indirect lighting on the player camera.

## Common Pitfalls

* **Assert when leaving Lumen:** The hardware ray tracing setting has no handler for its `Disabled` entry.
* **Ray tracing cannot be edited:** The RHI reports no ray tracing support.
* **Shadow choice reverts:** Applying ray tracing resets ray-traced shadows to match it.
* **No global illumination change:** The camera modifier is not attached, or the value was not applied.
* **Crash creating a setting by hand:** The Lumen tracing and shadow settings require the graphics subsystem as owner.

## Next Steps
* [Architecture: Lighting and Ray Tracing](limen-graphic-settings-system-lighting-and-ray-tracing.md)
* [`ULimenHardwareRayTracingSetting` API Reference](limen-graphic-settings-api-ulimen-hardware-ray-tracing-setting.md)
* [Rendering Quality](limen-graphic-settings-quickstart-rendering-quality.md)
