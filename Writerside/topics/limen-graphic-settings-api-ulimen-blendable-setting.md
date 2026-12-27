# ULimenBlendableSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenBlendableSetting.h"` |
 **Inherits** | `ULimenToggleSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This toggle setting controls a UObject implementing Unreal's blendable interface in the active camera's post-process settings. It registers a post-process evaluation callback during `SetDefaults`; that callback adds the configured asset with full weight when the setting's applied value equals the enabled entry and zero weight otherwise.

The class forces reapplication when the player controller changes so the current setting is maintained with a newly active camera. It does not directly apply an engine setting in `ApplySettingImplementation`; its effect is supplied through the subsystem's post-process evaluation delegate.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `BlendableAsset` | `TObjectPtr<UObject>` | `nullptr` | `EditAnywhere, Category="Blendable Setting", meta=(AllowedClasses="/Script/Engine.BlendableInterface")` | UObject asset expected to implement the Blendable Interface. The evaluation callback passes it to `FPostProcessSettings::AddBlendable`. |

## Functions

### `ULimenBlendableSetting`
```cpp
ULimenBlendableSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets development name `setting_blendable`, category `Post Process FX`, display name `Blendable Name`, description `Blendable Description.`, and enabled/disabled descriptions.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base implementation and registers `PostProcessSettingEvaluate` on the owner graphical subsystem's `OnPostProcessSettingEvaluate` delegate when that subsystem exists.

### `ShouldReApplyOnPlayerControllerChange`
```cpp
virtual bool ShouldReApplyOnPlayerControllerChange() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Always `true`.
* **Behavior:** Requests reapplication after player-controller changes; it does not call the base implementation.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(const bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `bUserRequest` — whether the apply came from a user request; unused.
* **Returns:** None.
* **Behavior:** Empty. The setting is consumed by the post-process callback instead.

### `PostProcessSettingEvaluate`
```cpp
void PostProcessSettingEvaluate(FPostProcessSettings& Settings);
```
* **Specifiers:** C++ only; private callback
* **Parameters:** `Settings` — post-process settings being assembled for the active camera.
* **Returns:** None.
* **Behavior:** In editor builds, checks that the asset is not already in the weighted blendables array, because the evaluation is expected to start from a new settings object. Adds the asset with weight `1.f` when `GetAppliedValue() == EnabledEntry`, otherwise `0.f`.

## Lifecycle & Usage Notes

Configure a blendable asset in the setting's `BlendableAsset` property and ensure the setting belongs to the graphical subsystem so its delegate registration occurs. The implementation uses the *applied* toggle state, not the pending/current state. In editor builds, a repeated asset in the weighted blendables array triggers a check.

## Related
* [Post-Process Effects](limen-graphic-settings-system-post-process-effects.md)
* [Graphic Settings Subsystem API Reference](limen-graphic-settings-api-ulimen-graphical-settings-subsystem.md)