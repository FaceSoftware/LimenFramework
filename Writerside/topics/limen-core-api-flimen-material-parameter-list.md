# FLimenMaterialParameterList

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Utils/BlueprintUtils.h"` |
| **Inherits** | Plain C++ struct |
| **Reflection** | `USTRUCT(DisplayName="FMaterialParameterList", BlueprintType)` |

## Purpose & Role

`FLimenMaterialParameterList` groups named [`FLimenMaterialParameter`](limen-core-api-flimen-material-parameter.md) values and applies them to one dynamic material instance. Its `TSet` uses parameter-name equality and hashing, so a name identifies one entry. The operators provide copy/move insertion, removal, and stream-style insertion; this is a lightweight value container, not a material instance owner.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Parameters` | `TSet<FLimenMaterialParameter>` | Empty set | `EditAnywhere` | Parameters keyed by their name-based equality/hash behavior. |

## Functions

### `FLimenMaterialParameterList`
```cpp
FLimenMaterialParameterList();
FLimenMaterialParameterList(const FLimenMaterialParameterList& Other);
FLimenMaterialParameterList(FLimenMaterialParameterList&& Other);
explicit FLimenMaterialParameterList(const FLimenMaterialParameter& Parameter);
explicit FLimenMaterialParameterList(FLimenMaterialParameter&& Parameter);
```
* **Specifiers:** C++ constructor overloads.
* **Parameters:** `Other` is copied or moved as indicated; `Parameter` initializes a one-element set by copy or move.
* **Returns:** None.
* **Behavior:** The default constructor creates an empty set. Copy and move constructors copy or move the set contents; single-parameter constructors add that entry.

### `operator=`
```cpp
FLimenMaterialParameterList& operator=(const FLimenMaterialParameterList& Other);
```
* **Specifiers:** C++ copy assignment.
* **Parameters:** `Other` — source list.
* **Returns:** Reference to this list.
* **Behavior:** Replaces `Parameters` with a copy of the source set.

### `operator+=` / `operator<<`
```cpp
FLimenMaterialParameterList& operator+=(const FLimenMaterialParameter& Parameter);
FLimenMaterialParameterList& operator+=(FLimenMaterialParameter&& Parameter);
FLimenMaterialParameterList& operator<<(const FLimenMaterialParameter& Parameter);
FLimenMaterialParameterList& operator<<(FLimenMaterialParameter&& Parameter);
```
* **Specifiers:** C++ copy/move insertion operators.
* **Parameters:** `Parameter` — entry to add.
* **Returns:** Reference to this list for chaining.
* **Behavior:** Both operator families add by copy or move to the `TSet`; an existing same-name entry follows `TSet` equality semantics.

### `operator-=`
```cpp
FLimenMaterialParameterList& operator-=(const FLimenMaterialParameter& Parameter);
```
* **Specifiers:** C++ operator.
* **Parameters:** `Parameter` — entry whose name is used to find the set element.
* **Returns:** Reference to this list for chaining.
* **Behavior:** Removes the matching set element; an absent name leaves the set unchanged.

### `ApplyTo`
```cpp
void ApplyTo(UMaterialInstanceDynamic* Material) const;
```
* **Specifiers:** C++ const method.
* **Parameters:** `Material` — target dynamic material; null is ignored.
* **Returns:** None.
* **Behavior:** Iterates through `Parameters` and calls `ApplyTo` for each entry. Application order is the `TSet` iteration order and is not specified as a stable ordering.

## Lifecycle & Usage Notes

The list owns value copies of its parameters; the texture reference inside each parameter is UObject-tracked. Applying a list does not retain or create the material instance and silently does nothing when passed `nullptr`.

## Related
* [Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md)
* [Quick Start](limen-core-quickstart-graphics-and-pso.md)
* [`FLimenMaterialParameter`](limen-core-api-flimen-material-parameter.md)