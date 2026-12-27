# FAbilityArray

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "Components/LimenAbilityComponent.h"` |
 **Inherits** | `FFastArraySerializer` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FAbilityArray` is the Fast Array container used by `ULimenAbilityComponent` to replicate ability entries with delta serialization. Each element is an `FAbilityArrayItem` holding a `ULimenAbilityBase` object reference. The serializer trait declaration in the header enables the struct's custom `NetDeltaSerialize` implementation.

This is component infrastructure rather than a gameplay-facing collection API. The component adds/removes entries and marks changed items or the entire array dirty when it performs supported lifecycle operations.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Items` | `TArray<FAbilityArrayItem>` | Empty | `UPROPERTY(Transient)` | Ability entries serialized by the Fast Array serializer. |

## Functions

### Array access operators

```cpp
TArray<FAbilityArrayItem>* operator->();
const TArray<FAbilityArrayItem>* operator->() const;
TArray<FAbilityArrayItem>* operator*();
const TArray<FAbilityArrayItem>* operator*() const;
```
* **Specifiers:** `C++ only`
* **Returns:** A pointer to `Items`. These operators provide container-style forwarding; they do not copy the array.

### `operator[]`

```cpp
FAbilityArrayItem& operator[](const int32 Index);
const FAbilityArrayItem& operator[](const int32 Index) const;
```
* **Specifiers:** `C++ only`
* **Parameters:** Zero-based `Index`.
* **Returns:** The indexed array entry.
* **Behavior:** Uses `check(Items.IsValidIndex(Index))`; an invalid index triggers the check rather than returning a fallback.

### Array conversions

```cpp
operator TArray<FAbilityArrayItem>&();
operator const TArray<FAbilityArrayItem>&();
```
* **Specifiers:** `C++ only`
* **Returns:** A reference to the underlying `Items` array, mutable or const.

### `NetDeltaSerialize`

```cpp
bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms);
```
* **Specifiers:** `C++ only`
* **Parameters:** Fast Array replication delta information.
* **Returns:** The result of `FastArrayDeltaSerialize<FAbilityArrayItem, FAbilityArray>(Items, DeltaParms, *this)`.
* **Behavior:** Serializes changed ability entries rather than serializing the full array each update.

## Lifecycle & Usage Notes

The component's registered-subobject replication carries the ability UObjects, while this Fast Array replicates entry membership and deltas. When mutating entries outside component-managed methods, callers must follow Fast Array dirty-marking rules; this struct's operators do not mark items or arrays dirty automatically.

## Related
* [Ability Component System](limen-ability-system-system-ability-component.md)
* [Quick Start: Ability Component](limen-ability-system-quickstart-ability-component.md)
* [FAbilityArrayItem](limen-ability-system-api-f-ability-array-item.md)
* [ULimenAbilityComponent](limen-ability-system-api-ulimen-ability-component.md)