# ULimenSensitivitySetting

 | |
 :--- | :--- |
 **Module** | `LimenKeyBindSettings` |
 **Header** | `#include "Settings/LimenSensitivitySetting.h"` |
 **Inherits** | `ULimenValueSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This value setting scales an Enhanced Input action by writing the setting's current numeric value into an `UInputModifierScalar` on the action's mapping. It resolves either the controller's mapping context or the current pawn's context, depending on configuration, and requests an Enhanced Input mapping rebuild after changing a scalar modifier.

The setting changes an existing scalar modifier; it does not create one. It is intended for use with a mapping that includes the configured action and a scalar modifier.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `BoundInputAction` | `TObjectPtr<const UInputAction>` | `nullptr` | `EditAnywhere, Category="Sensitivity Setting"` | Action whose mapping is searched for a scalar modifier. |
 `bInputActionBoundToPlayerController` | `bool` | `false` | `EditAnywhere, Category="Sensitivity Setting"` | When true, resolves the controller's context; otherwise resolves the current pawn's context. |

## Functions

### `ULimenSensitivitySetting`
```cpp
ULimenSensitivitySetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets the setting id to `setting_sensitivity`, category to `Mouse`, display name to `Mouse Sensitivity`, description to `Multiplier for mouse movement.`, one displayed decimal place, value range from `0` through `10`, and default value `1`. It initializes `bInputActionBoundToPlayerController` to `false`.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** `ULimenSetting` override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the base implementation, then tries to retrieve `ULimenKeyBindSubsystem` from the owner subsystem. If that is invalid, it tries the owning local player's subsystem, then checks that the result is valid.

### `ShouldReApplyOnPawnChange`
```cpp
virtual bool ShouldReApplyOnPawnChange() const override;
```
* **Specifiers:** `ULimenValueSetting` override
* **Parameters:** None.
* **Returns:** Always `true`.
* **Behavior:** Requests reapplication when the controlled pawn changes; it does not use the parent's result.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(bool bUserRequest = false) override;
```
* **Specifiers:** `ULimenSetting` override
* **Parameters:** `bUserRequest` — Forwarded to the base setting implementation.
* **Returns:** Nothing.
* **Behavior:** Calls the parent implementation, resolves the controller or pawn mapping context selected by `bInputActionBoundToPlayerController`, and returns if there is no context or no mapping for `BoundInputAction`. It scans matching mappings for a `UInputModifierScalar`; when found, sets its `Scalar` to `FVector(GetCurrentValue())`, requests a mapping rebuild with default options and `Rebuild`, then returns. If no scalar modifier is found, it makes no change.

## Lifecycle & Usage Notes

Configure `BoundInputAction` and ensure the selected context contains that action with a scalar modifier. The implementation's predicate calls `IsA<UInputModifierScalar>()` on each modifier pointer without checking for a null element first, so an empty/null modifier entry can be dereferenced. A valid key-bind subsystem is required by `SetDefaults`.

<!-- BUG: The modifier search dereferences each modifier pointer without a null check; a null modifier entry can crash setting application. -->

## Related
* [Input Sensitivity System](limen-key-bind-settings-system-input-sensitivity.md)
* [Input Sensitivity Quick Start](limen-key-bind-settings-quickstart-input-sensitivity.md)