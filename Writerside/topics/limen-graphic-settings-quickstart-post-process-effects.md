# Post-Process Effects

## Prerequisites
- **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenGraphicSettings", "LimenModularSettings", "Core", "CoreUObject", "Engine", "LimenCore" });
  ```
- **Required Setup:** Enable the subsystem as shown in [Graphic Settings Subsystem](limen-graphic-settings-quickstart-settings-subsystem.md) and add:
  ```ini
  +SettingsList=/Script/LimenGraphicSettings.LimenBrightnessSetting
  +SettingsList=/Script/LimenGraphicSettings.LimenMotionBlurSetting
  +SettingsList=/Script/LimenGraphicSettings.LimenChromaticAberrationSetting
  ```

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Subsystems/LimenGraphicalSettingsSubsystem.h"
#include "Settings/LimenBrightnessSetting.h"
#include "Settings/LimenMotionBlurSetting.h"
#include "Settings/LimenChromaticAberrationSetting.h"
#include "UObject/UObjectIterator.h"
```

### 2. Core Usage
```cpp
void ApplyLimenPostProcessChoices()
{
	TObjectIterator<ULimenGraphicalSettingsSubsystem> It;
	if (!It) { return; }
	ULimenGraphicalSettingsSubsystem* Subsystem = *It;

	if (auto* Brightness = Subsystem->GetItem<ULimenBrightnessSetting>())
	{
		// Start from the current value so the limit fields are kept.
		FUserBrightnessData Data = Brightness->GetCurrentValue();
		Data.HighToneValue = 1.2f; // Limits: 0.5 to 2 by default.
		Data.LowToneValue = 0.9f;  // Limits: 0 to 1.5 by default.
		if (Brightness->SetNewValue(Data))
		{
			Brightness->ApplySetting(true);
		}
	}

	if (auto* MotionBlur = Subsystem->GetItem<ULimenMotionBlurSetting>())
	{
		if (MotionBlur->SetNewValue(0.2f))
		{
			MotionBlur->ApplySetting(true);
		}
	}

	if (auto* Fringe = Subsystem->GetItem<ULimenChromaticAberrationSetting>())
	{
		if (Fringe->SetNewValue(0.f))
		{
			Fringe->ApplySetting(true);
		}
	}

	// Your own contribution, evaluated together with the settings.
	Subsystem->OnPostProcessSettingEvaluate.AddLambda([](FPostProcessSettings& Settings)
	{
		Settings.bOverride_VignetteIntensity = true;
		Settings.VignetteIntensity = 0.6f;
	});
}
```

Call this once. Each call adds another delegate listener.

### 3. Add a blendable option

`ULimenBlendableSetting` needs an asset. Create one subclass for each effect:

```cpp
// MySharpenSetting.h
#pragma once

#include "CoreMinimal.h"
#include "Materials/MaterialInterface.h"
#include "Settings/LimenBlendableSetting.h"
#include "UObject/ConstructorHelpers.h"
#include "MySharpenSetting.generated.h"

UCLASS()
class UMySharpenSetting : public ULimenBlendableSetting
{
	GENERATED_BODY()

public:
	UMySharpenSetting()
	{
		static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Game/PostProcess/M_Sharpen.M_Sharpen"));
		BlendableAsset = Material.Object;
		DevelopmentName = TEXT("setting_sharpen");
		DisplayName = FText::FromString(TEXT("Sharpen"));
	}
};
```

Replace the material path with your own post-process material, then add the subclass to `SettingsList`.

## Verification

* Motion blur disappears or weakens in play after the value is applied.
* The vignette from the lambda is visible on the player camera.
* `Subsystem->GetCameraModifier()` returns a non-null object. If it does not, no post-process option can take effect.

## Common Pitfalls

* **Changing a value without applying it:** The camera reads the applied value.
* **Brightness is rejected:** A value is non-finite or outside the limits of `DefaultValue`, or the setting cannot be edited. An error is logged.
* **Editor assert with blendables:** Two settings use the same asset, or the baseline settings already contain it.
* **Depth of field does nothing:** The pawn needs a `ULimenCameraComponent`, and that component is documented not to use the flag.
* **A post-process volume seems ignored:** Settings written by this modifier take part in the camera blend and can replace the volume's value.

## Next Steps
* [Architecture: Post-Process Effects](limen-graphic-settings-system-post-process-effects.md)
* [`ULimenGraphicalSettingsCameraModifier` API Reference](limen-graphic-settings-api-ulimen-graphical-settings-camera-modifier.md)
* [Graphic Settings Subsystem](limen-graphic-settings-quickstart-settings-subsystem.md)
