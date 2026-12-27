# FAttributeArrayItem

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "Components/LimenAbilityComponent.h"` |
 **Inherits** | `FFastArraySerializerItem` |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

`FAttributeArrayItem` is one Fast Array entry in `FAttributeArray`. It holds a reflected UObject pointer to a `ULimenAttributeBase` instance for the owning component's replicated attribute collection and provides pointer-like operators for accessing that object.

Its replication callbacks are empty; it does not initialize, deinitialize, or broadcast attribute updates when an entry is replicated. Lifecycle and authority cleanup are handled by `ULimenAbilityComponent` and the attribute object.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Item` | `TObjectPtr<ULimenAttributeBase>` | `nullptr` | `UPROPERTY()` | Referenced attribute held by this array entry. |

## Functions

### `FAttributeArrayItem`

```cpp
FAttributeArrayItem() = default;
explicit FAttributeArrayItem(ULimenAttributeBase* Attribute);
```
* **Specifiers:** `C++ only`
* **Parameters:** The explicit overload stores the supplied attribute pointer; the default overload leaves it empty.

### `Reset`

```cpp
void Reset();
```
* **Specifiers:** `C++ only`
* **Behavior:** Clears `Item` by assigning `nullptr`.

### `operator=`

```cpp
FAttributeArrayItem& operator=(ULimenAttributeBase* Attribute);
```
* **Specifiers:** `C++ only`
* **Behavior:** Assigns the attribute pointer and returns this entry.

### `operator==`

```cpp
bool operator==(const FAttributeArrayItem& Other) const;
```
* **Specifiers:** `C++ only`
* **Returns:** Whether the two entries refer to the same attribute UObject pointer, including equality when both are null.

### `operator->`

```cpp
ULimenAttributeBase* operator->() const;
ULimenAttributeBase* operator->();
```
* **Specifiers:** `C++ only`
* **Returns:** The stored pointer from `Item.Get()`; may be null.

### `operator*`

```cpp
ULimenAttributeBase* operator*();
ULimenAttributeBase* operator*() const;
```
* **Specifiers:** `C++ only`
* **Returns:** The stored pointer from `Item.Get()`; may be null.

### Fast Array callbacks

```cpp
void PreReplicatedRemove(const FAttributeArray& InArraySerializer);
void PostReplicatedAdd(const FAttributeArray& InArraySerializer);
void PostReplicatedChange(const FAttributeArray& InArraySerializer);
FString GetDebugString();
```
* **Specifiers:** `C++ only`
* **Behavior:** The three replication callbacks are empty. `GetDebugString()` returns an empty string.

## Lifecycle & Usage Notes

The attribute component stores entries in `FAttributeArray` and creates their UObjects with the component as outer. Check `Item` before calling through either pointer operator. `Reset()` only clears this entry and does not freeze, deinitialize, or unregister the attribute.

## Related
* [Ability Component System](limen-ability-system-system-ability-component.md)
* [Quick Start: Ability Component](limen-ability-system-quickstart-ability-component.md)
* [FAttributeArray](limen-ability-system-api-f-attribute-array.md)
* [ULimenAbilityComponent](limen-ability-system-api-ulimen-ability-component.md)