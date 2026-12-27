# ULimenGlobalIlluminationSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenGlobalIlluminationSetting.h"` |
 **Inherits** | `ULimenSelectionSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This selection setting exposes Lumen, screen-space global illumination, and disabled modes. Its callback contributes the selected dynamic-illumination method to the active camera's `FPostProcessSettings`; other settings use the applied method to determine whether their own modes are applicable.

The option identifiers are stored in three editable `FName` properties, initialized from the constructor-created selection entries. `GetAppliedGlobalIlluminationMethod` converts the applied selection identifier into Unreal's `EDynamicGlobalIlluminationMethod` value.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `LumenEntryId` | `FName` | ID of the constructor's Lumen entry | `EditAnywhere, Category="Global Illumination Setting"` | Identifier used to map the Lumen option to `EDynamicGlobalIlluminationMethod::Lumen`. |
| `ScreenSpaceEntryId` | `FName` | ID of the constructor's Screen-Space entry | `EditAnywhere, Category="Global Illumination Setting"` | Identifier used to map the screen-space option to `ScreenSpace`. |
| `DisabledEntryId` | `FName` | ID of the constructor's Disabled entry | `EditAnywhere, Category="Global Illumination Setting"` | Identifier used to map the disabled option to `None`. |

## Functions

### `ULimenGlobalIlluminationSetting`
```cpp
ULimenGlobalIlluminationSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets metadata to `setting_gimode` / `Graphics` / `Global Illumination`, creates three selection entries (`Lumen`, `Screen-Space`, `Disabled`), sets Lumen as the default, and stores the entries' IDs in the corresponding properties.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base implementation and, when the owner graphical subsystem exists, registers `PostProcessSettingEvaluate` on its post-process evaluation delegate.

### `GetAppliedGlobalIlluminationMethod`
```cpp
EDynamicGlobalIlluminationMethod::Type GetAppliedGlobalIlluminationMethod() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `Lumen`, `ScreenSpace`, or `None` according to the applied selection ID.
* **Behavior:** Compares the applied entry ID with the configured IDs. The implementation checks that any remaining ID equals `DisabledEntryId` before returning `None`.

### `PostProcessSettingEvaluate`
```cpp
void PostProcessSettingEvaluate(FPostProcessSettings& Settings);
```
* **Specifiers:** C++ only; private callback
* **Parameters:** `Settings` — post-process settings being assembled for the camera.
* **Returns:** None.
* **Behavior:** Verifies the applied entry is in `PossibleSelections`, enables the dynamic-global-illumination override, maps its ID to Lumen or Screen-Space (otherwise checks it is the disabled entry), and writes the method to `DynamicGlobalIlluminationMethod`.

## Lifecycle & Usage Notes

The callback is subscribed during `SetDefaults`. The API reads the applied selection for both its public conversion method and post-process contribution; a customized identifier must match the corresponding property exactly.

## Related
* [Lighting and Ray Tracing](limen-graphic-settings-system-lighting-and-ray-tracing.md)
* [Graphic Settings Subsystem API Reference](limen-graphic-settings-api-ulimen-graphical-settings-subsystem.md)