# ULimenValueSetting

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "Settings/LimenValueSetting.h"` |
 **Inherits** | `ULimenSetting`, `Limen::ModularSettings::TLimenSettingInterface<float>` |
 **Reflection** | `UCLASS(Abstract, Blueprintable, BlueprintType)` |

## Purpose & Role

`ULimenValueSetting` represents a numeric setting constrained by a two-endpoint range. It keeps pending and applied float values separately, exposes range and precision metadata to widgets, serializes the applied value as text, and delegates side effects to the concrete class through `ApplySettingImplementation`.

Validation requires a finite value within an inclusive, finite range of exactly two elements. It does not snap values to `MinValuePerChange`; that increment is metadata derived from display precision.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `ValueRange` | `TArray<float>` | Empty until authored | Protected `EditAnywhere` | Valid endpoints are minimum at index 0 and maximum at index 1. |
| `DefaultSettingValue` | `float` | `0.f` | `EditAnywhere` | Value staged by reset/default initialization. |
| `DecimalsDisplayed` | `int32` | `0` | `EditAnywhere`, `ClampMin="0"` | Precision used to derive the displayed increment. |
| `CurrentSettingValue` | `float` | `0.f` | Private C++ member | Pending value returned by `GetCurrentValue()`. |
| `AppliedSettingValue` | `float` | Not explicitly initialized | Private C++ member | Last committed value returned by `GetAppliedValue()`. |
| `StringValue` | `FString` | Empty | `SaveGame` | Sanitized text form of the applied/default value used for serialization. |
| `MinValuePerChange` | `float` | `1.f` | Private C++ member | Set to `10^-DecimalsDisplayed`; not enforced by `SetNewValue()`. |

## Functions

### `ULimenValueSetting`
```cpp
ULimenValueSetting();
```
* **Specifiers:** C++ constructor
* **Behavior:** Initializes the default/current values and precision to zero, with initial increment `1.f`.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** Blueprint-callable override inherited from `ULimenSetting`.
* **Behavior:** Computes `MinValuePerChange` as `FMath::Pow(10.f, -DecimalsDisplayed)`.

### `GetMinValuePerChange`, `GetDecimalCount`
```cpp
float GetMinValuePerChange() const;
int32 GetDecimalCount() const;
```
* **Specifiers:** C++ only
* **Returns:** Derived increment and configured decimal-place count, respectively.

### `SetNewValue`
```cpp
virtual bool SetNewValue(const float& NewValue) override;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen Modular Settings|Settings|Value Setting")`
* **Parameters:** `NewValue` — Must be finite and within the inclusive configured range.
* **Returns:** `true` on success; `false` if `CanEdit()` or range validation fails.
* **Behavior:** Rejection logs and leaves state unchanged. Success updates pending value, marks it unapplied, and broadcasts `OnSettingUpdated`.

### `IsValueValid`
```cpp
virtual bool IsValueValid(const float& Test) override;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen Modular Settings|Settings|Value Setting")`
* **Returns:** `true` only when the range has two finite endpoints, `Test` is finite, and it lies inclusively between them.

### `GetSettingValues`
```cpp
virtual const TArray<float>& GetSettingValues() const & override final;
```
* **Specifiers:** Blueprint-callable final override
* **Returns:** Const reference to `ValueRange`, i.e. the endpoints rather than an enumerated set of increments.

### `GetCurrentValue`, `GetAppliedValue`
```cpp
virtual float GetCurrentValue() const override final;
virtual float GetAppliedValue() const override final;
```
* **Specifiers:** Blueprint-callable final overrides
* **Returns:** The pending value and last applied value respectively.

### `PostDataLoaded`
```cpp
virtual void PostDataLoaded() override;
```
* **Specifiers:** C++ storage callback override
* **Behavior:** Calls the base callback to close the load gate, parses `StringValue` with `FCString::Atof`, and checks the result with `IsValueValid()`. If invalid, logs an error and stages the configured default. If valid, stores the loaded number in both current and applied fields, marks the setting unapplied, and broadcasts `OnSettingUpdated`. In either case it calls `ApplySetting()` only when `CanEdit()` is true.

### `StoreAppliedValueFromCurrentValue`, `SetDefaultValueImplementation`
```cpp
virtual void StoreAppliedValueFromCurrentValue() override final;
virtual void SetDefaultValueImplementation() override;
```
* **Specifiers:** Protected C++ overrides
* **Behavior:** The former copies current to applied and serializes via `FString::SanitizeFloat`; the latter sets current and serialized text from `DefaultSettingValue`.

## Delegates & Events

Inherited `OnSettingUpdated` fires after successful pending value changes; `OnSettingApplied` fires after the apply hook and applied-state copy.

## Lifecycle & Usage Notes

Configure a two-float finite range and a default that is valid for it before subsystem initialization. Initialization calls `SetDefaults()`, stages the default, then applies it. Loading validates the parsed number; invalid data stages the default, while valid data is restored even when editing is disabled. A non-editable setting is not pushed to its target during loading. Because parsing uses `FCString::Atof`, malformed text can convert to `0.f` and pass validation when zero is in range.

<!-- BUG: PostDataLoaded() does not distinguish malformed saved text from a valid zero; FCString::Atof returns zero for unparseable text, which is accepted if zero is in range. -->

## Related
* [Setting Types System](limen-modular-settings-system-setting-types.md)
* [Quick Start: Setting Types](limen-modular-settings-quickstart-setting-types.md)
* [ULimenSetting API](limen-modular-settings-api-ulimen-setting.md)