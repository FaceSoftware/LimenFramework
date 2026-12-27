# ULimenGraphicalSettingsCameraModifier

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "CameraModifiers/LimenGraphicalSettingsCameraModifier.h"` |
 **Inherits** | `UCameraModifier` |
 **Reflection** | `UCLASS()`; the C++ class is not marked with the module export macro |

## Purpose & Role

This camera modifier is the post-process bridge between the active camera and `ULimenGraphicalSettingsSubsystem`. Its base post-process settings seed each evaluation, then the subsystem's native evaluation delegate lets registered settings apply their contributions. The subsystem creates and binds it when a non-null player controller is associated.

The modifier is declared in a public header but lacks `LIMENGRAPHICSETTINGS_API`; it is intended as the configured internal module modifier, not a class exported for arbitrary cross-module subclassing.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `BasePostProcessSettings` | `FPostProcessSettings` | Default-constructed settings | `EditAnywhere, Category="Graphical Settings Camera Modifier"` | Base values copied to the camera's post-process settings on every modifier evaluation before subsystem listeners contribute. |

## Functions

### `BindSubsystem`
```cpp
void BindSubsystem(ULimenGraphicalSettingsSubsystem* GraphicalSettingsSubsystem);
```
* **Specifiers:** C++ only
* **Parameters:** `GraphicalSettingsSubsystem` — subsystem supplying post-process contributions; may be null, in which case no subsystem delegate is broadcast during evaluation.
* **Returns:** None.
* **Behavior:** Assigns the subsystem to a `TWeakObjectPtr`; it does not own the subsystem or register a delegate itself.

### `ModifyPostProcess`
```cpp
virtual void ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `DeltaTime` — frame delta forwarded to `UCameraModifier`; `PostProcessBlendWeight` — output blend weight; `PostProcessSettings` — settings to modify.
* **Returns:** None.
* **Behavior:** Calls the base implementation first, then replaces `PostProcessSettings` with `BasePostProcessSettings` and sets the blend weight to `1.0`. If the weak subsystem reference is valid, broadcasts `OnPostProcessSettingEvaluate` with the settings by reference so setting instances can modify them.

## Lifecycle & Usage Notes

The owning subsystem stores the modifier weakly and supplies its binding after creating the modifier on a player's camera manager. The implementation resets the supplied settings struct to the configured base on each call; contributions should therefore be made through the subsystem delegate rather than by expecting previous frame changes to persist.

## Related
* [Post-Process Effects](limen-graphic-settings-system-post-process-effects.md)
* [Graphic Settings Subsystem API Reference](limen-graphic-settings-api-ulimen-graphical-settings-subsystem.md)