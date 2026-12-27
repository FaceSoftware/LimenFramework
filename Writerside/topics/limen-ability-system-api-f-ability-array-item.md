# FAbilityArrayItem

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "Components/LimenAbilityComponent.h"` |
 **Inherits** | `FFastArraySerializerItem` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FAbilityArrayItem` is one Fast Array entry in `FAbilityArray`. It stores a UObject reference to a `ULimenAbilityBase` instance for replication as part of the owning `ULimenAbilityComponent`'s ability collection. The entry supplies pointer-like accessors so component code can treat it as the referenced ability.

Its Fast Array replication callbacks are empty, so this item does not itself initialize, deinitialize, or notify the component when replication adds, changes, or removes an entry. The component's normal initial setup and replicated subobject handling provide the surrounding lifecycle.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Item` | `TObjectPtr<ULimenAbilityBase>` | `nullptr` | `UPROPERTY()` | Referenced ability object held by this array entry. |

## Functions

### `FAbilityArrayItem`

```cpp
FAbilityArrayItem() = default;
explicit FAbilityArrayItem(ULimenAbilityBase* Ability);
```
* **Specifiers:** `C++ only`
* **Parameters:** The explicit overload stores `Ability`, which may be null; the default overload leaves the object reference empty.

### `Reset`

```cpp
void Reset();
```
* **Specifiers:** `C++ only`
* **Behavior:** Sets `Item` to `nullptr`.

### `operator=`

```cpp
FAbilityArrayItem& operator=(ULimenAbilityBase* Ability);
```
* **Specifiers:** `C++ only`
* **Behavior:** Assigns the referenced ability and returns this entry.

### `operator->`

```cpp
ULimenAbilityBase* operator->();
ULimenAbilityBase* operator->() const;
```
* **Specifiers:** `C++ only`
* **Returns:** The stored pointer from `Item.Get()`; may be null.

### `operator*`

```cpp
ULimenAbilityBase* operator*();
ULimenAbilityBase* operator*() const;
```
* **Specifiers:** `C++ only`
* **Returns:** The stored pointer from `Item.Get()`; may be null. This overload does not check the reference before returning it.

### Fast Array callbacks

```cpp
void PreReplicatedRemove(const FAbilityArray& InArraySerializer);
void PostReplicatedAdd(const FAbilityArray& InArraySerializer);
void PostReplicatedChange(const FAbilityArray& InArraySerializer);
FString GetDebugString();
```
* **Specifiers:** `C++ only`
* **Behavior:** The three replication callbacks are empty. `GetDebugString()` returns an empty string.

## Lifecycle & Usage Notes

The component's `FAbilityArray` contains entries and owns them through its reflected UObject references; the component creates ability objects with itself as the outer. Check for null before dereferencing an entry. Resetting an entry only clears its pointer and does not deinitialize or unregister the ability.

## Related
* [Ability Component System](limen-ability-system-system-ability-component.md)
* [Quick Start: Ability Component](limen-ability-system-quickstart-ability-component.md)
* [FAbilityArray](limen-ability-system-api-f-ability-array.md)
* [ULimenAbilityComponent](limen-ability-system-api-ulimen-ability-component.md)