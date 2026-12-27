# FAttributeArray

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "Components/LimenAbilityComponent.h"` |
 **Inherits** | `FFastArraySerializer` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FAttributeArray` is the Fast Array container used by `ULimenAbilityComponent` for delta replication of its attribute entries. Its elements are `FAttributeArrayItem` wrappers around `ULimenAttributeBase` objects, and `NetDeltaSerialize` forwards to Unreal's Fast Array delta serializer.

The ability component owns collection lifecycle and replication registration. This struct's accessors are convenience wrappers over its `Items` array and do not enforce dirty marking when callers mutate it directly.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Items` | `TArray<FAttributeArrayItem>` | Empty | `UPROPERTY(Transient)` | Attribute entries serialized by the Fast Array serializer. |

## Functions

### Array access operators

```cpp
TArray<FAttributeArrayItem>* operator->();
const TArray<FAttributeArrayItem>* operator->() const;
TArray<FAttributeArrayItem>* operator*();
const TArray<FAttributeArrayItem>* operator*() const;
```
* **Specifiers:** `C++ only`
* **Returns:** A pointer to the underlying `Items` array; no copy is made.

### `operator[]`

```cpp
FAttributeArrayItem& operator[](const int32 Index);
const FAttributeArrayItem& operator[](const int32 Index) const;
```
* **Specifiers:** `C++ only`
* **Parameters:** Zero-based array index.
* **Returns:** The selected entry.
* **Behavior:** Checks `Items.IsValidIndex(Index)` and triggers a check failure for invalid indices.

### Array conversions

```cpp
operator TArray<FAttributeArrayItem>&();
operator const TArray<FAttributeArrayItem>&();
```
* **Specifiers:** `C++ only`
* **Returns:** A reference to the underlying mutable or const array.

### `NetDeltaSerialize`

```cpp
bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms);
```
* **Specifiers:** `C++ only`
* **Parameters:** Fast Array replication delta information.
* **Returns:** The result of `FastArrayDeltaSerialize<FAttributeArrayItem, FAttributeArray>(Items, DeltaParms, *this)`.
* **Behavior:** Serializes changed attribute entries using Fast Array delta serialization.

## Lifecycle & Usage Notes

The component manages authoritative creation and destruction of the attribute subobjects and marks array entries dirty in its own methods. If external code changes `Items` directly, it must mark the affected item or array dirty itself; the accessor and conversion operators do not do so.

## Related
* [Ability Component System](limen-ability-system-system-ability-component.md)
* [Quick Start: Ability Component](limen-ability-system-quickstart-ability-component.md)
* [FAttributeArrayItem](limen-ability-system-api-f-attribute-array-item.md)
* [ULimenAbilityComponent](limen-ability-system-api-ulimen-ability-component.md)