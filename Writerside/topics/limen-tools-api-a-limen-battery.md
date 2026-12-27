# ALimenBattery

 | |
 :--- | :--- |
 **Module** | `LimenTools` |
 **Header** | `#include "Actors/LimenBattery.h"` |
 **Inherits** | `ALimenItemBase` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenBattery` is an inventory item whose capacity is represented by a `ULimenBatteryAttribute` subobject. It provides the battery-facing operations to test whether charge is empty, query remaining charge as a percentage, and subtract charge. The class does not connect itself to a flashlight or other tool; gameplay code decides which battery to drain and when.

The actor constructs its attribute as a default subobject and initializes it in `OnConstruction`. Its capacity pointer is private, but the attribute is exposed to callers through `GetBatteryCapacity()`.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Capacity` | `TObjectPtr<ULimenBatteryAttribute>` | Created as the `BatteryAttribute` default subobject | `UPROPERTY()` | Private attribute object holding the battery's charge. `OnConstruction()` initializes it; the query and drain methods delegate to it. |
 `SavedCharge` | `float` | `-1.f` (`NoSavedCharge`) | `UPROPERTY(SaveGame)` | Private staging value for charge serialization. A nonnegative value indicates a saved charge to apply immediately or after construction. |

## Functions

### `ALimenBattery`
```cpp
ALimenBattery();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Disables actor ticking, creates the `ULimenBatteryAttribute` default subobject named `BatteryAttribute`, and checks that the resulting pointer is valid.

### `OnConstruction`
```cpp
virtual void OnConstruction(const FTransform& Transform) override;
```
* **Specifiers:** Override of `ALimenItemBase::OnConstruction`.
* **Parameters:** `Transform` — the construction transform passed to the superclass.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass implementation, initializes `Capacity`, and if `SavedCharge` contains a nonnegative staged value, applies it to the attribute and resets the staging value to the `-1.f` sentinel. This reapplies charge loaded before construction after initialization.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** Override of `ALimenItemBase::BeginPlay`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls only the superclass implementation; this class adds no additional begin-play work.

### `Serialize`
```cpp
virtual void Serialize(FArchive& Ar) override;
```
* **Specifiers:** Override of `AActor::Serialize` through `ALimenItemBase`.
* **Parameters:** `Ar` — archive used to serialize the actor; charge handling runs only when it is a SaveGame archive and `Capacity` is valid.
* **Returns:** Nothing.
* **Behavior:** On saving, copies the attribute's current charge into `SavedCharge` before calling the superclass. On loading, resets the staging value to the `-1.f` sentinel before the superclass reads the archive; if a nonnegative charge was loaded, applies it to the attribute. A value loaded before actor initialization remains staged so `OnConstruction()` can initialize the attribute and reapply that charge. Saving or loading on an already initialized actor clears the staging value after processing. Non-SaveGame archives and a missing capacity delegate directly to the superclass without charge handling.

### `ShouldLoadData`
```cpp
virtual bool ShouldLoadData() const override;
```
* **Specifiers:** Override of `ALimenItemBase::ShouldLoadData`.
* **Parameters:** None.
* **Returns:** The value returned by `ALimenItemBase::ShouldLoadData()`.
* **Behavior:** Directly returns the superclass result; the battery does not change the inherited load policy.

### `ShouldSaveData`
```cpp
virtual bool ShouldSaveData() const override;
```
* **Specifiers:** Override of `ALimenItemBase::ShouldSaveData`.
* **Parameters:** None.
* **Returns:** The value returned by `ALimenItemBase::ShouldSaveData()`.
* **Behavior:** Directly returns the superclass result; the battery does not change the inherited save policy.

### `IsEmpty`
```cpp
bool IsEmpty() const;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** The result of `Capacity->IsEmpty()`.
* **Behavior:** Delegates the empty-charge check to the capacity attribute. It does not check whether `Capacity` is null.

### `GetPercentage`
```cpp
float GetPercentage() const;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `0` if `Capacity` is null; otherwise the attribute's current value as a percentage of maximum capacity.
* **Behavior:** Reads the charge percentage from the capacity attribute without modifying it.

### `Drain`
```cpp
void Drain(const float Value);
```
* **Specifiers:** `C++ only`
* **Parameters:** `Value` — requested amount to remove; its absolute value is used, so negative requests also drain charge.
* **Returns:** Nothing.
* **Behavior:** Calls `Capacity->ModifyValueBy(-FMath::Abs(Value))`. This method does not clamp the requested amount itself. It does not check whether `Capacity` is null.

### `GetBatteryCapacity`
```cpp
ULimenBatteryAttribute* GetBatteryCapacity() const;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** The raw pointer held by `Capacity`, or `nullptr` if it is unset.
* **Behavior:** Returns `Capacity.Get()`; it does not create or initialize an attribute.

## Lifecycle & Usage Notes

The capacity object is created with the actor, and `OnConstruction()` initializes it after calling the parent hook. `BeginPlay()` adds no further setup. The constructor disables ticking. SaveGame serialization stores the current charge directly, including zero; the negative `SavedCharge` sentinel distinguishes an absent charge, and a pre-initialization load is reapplied after attribute initialization. The load/save predicates simply preserve the item base policy. `Drain()` and `IsEmpty()` dereference the capacity pointer directly, so use the initialized actor-owned attribute; only `GetPercentage()` handles a null pointer explicitly.

```cpp
if (Battery && !Battery->IsEmpty())
{
    Battery->Drain(5.0f);
    const float RemainingPercent = Battery->GetPercentage();
}
```

## Related
* [Battery System](limen-tools-system-battery.md)
* [Battery Quick Start](limen-tools-quickstart-battery.md)
* [Module Overview](limen-tools-overview.md)