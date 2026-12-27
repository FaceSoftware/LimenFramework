# ULimenStorageItem

| |
:--- | :--- |
**Module** | `LimenStorage` |
**Header** | `#include "LimenStorageItem.h"` |
**Inherits** | `UObject`, `ILimenSaveObjectInterface` |
**Reflection** | `UCLASS(Abstract, Blueprintable, BlueprintType)` |

## Purpose & Role

`ULimenStorageItem` is the abstract UObject base for objects managed by LimenStorage. Derive a concrete class for each kind of record that needs to be looked up, retained, or serialized. The base class supplies identity and display metadata and implements the save-object hooks used by the save-data pipeline; it does not register itself with storage or write data independently.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `DevelopmentName` | `FName` | Default-constructed (`NAME_None`) | `EditAnywhere, Category="Storage Item"` | Development identifier. The base implementation also returns this value as the deterministic save identifier. |
| `Category` | `FText` | Default-constructed (empty) | `EditAnywhere, Category="Storage Item"` | Text category used by storage category queries. Comparisons in the subsystem use `FText::CompareTo`. |
| `DisplayName` | `FText` | Default-constructed (empty) | `EditAnywhere, Category="Storage Item"` | Player-facing text used by display-name lookups. |

## Functions

### `GetDevelopmentName`
```cpp
FName GetDevelopmentName() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Archives")`
* **Parameters:** None.
* **Returns:** The current `DevelopmentName` value.
* **Behavior:** Returns the property directly without transforming or validating it.

### `GetCategory`
```cpp
FText GetCategory() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Archives")`
* **Parameters:** None.
* **Returns:** The current `Category` value.
* **Behavior:** Returns the property directly.

### `GetDisplayName`
```cpp
FText GetDisplayName() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Archives")`
* **Parameters:** None.
* **Returns:** The current `DisplayName` value.
* **Behavior:** Returns the property directly.

### `ShouldSaveData`
```cpp
virtual bool ShouldSaveData() const override;
```
* **Specifiers:** C++ interface override.
* **Parameters:** None.
* **Returns:** `true` in the base implementation.
* **Behavior:** The storage save pass calls this predicate and serializes only items for which it returns `true`. A derived item can override it to opt out conditionally.

### `ShouldLoadData`
```cpp
virtual bool ShouldLoadData() const override;
```
* **Specifiers:** C++ interface override.
* **Parameters:** None.
* **Returns:** `true` in the base implementation.
* **Behavior:** The static-policy loader checks this predicate before loading a record into an existing item. The base implementation permits loading.

### `PreDataSaved`
```cpp
virtual void PreDataSaved() override;
```
* **Specifiers:** C++ interface override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty hook in this class, available for a derived item to prepare its data before the save interface serializes it.

### `PostDataSaved`
```cpp
virtual void PostDataSaved() override;
```
* **Specifiers:** C++ interface override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty hook in this class, available for a derived item to perform work after serialization.

### `PreDataLoaded`
```cpp
virtual void PreDataLoaded() override;
```
* **Specifiers:** C++ interface override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty hook in this class, available for a derived item to prepare before its saved values are applied.

### `PostDataLoaded`
```cpp
virtual void PostDataLoaded() override;
```
* **Specifiers:** C++ interface override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty hook in this class, available for a derived item to react after its saved values are applied.

### `GetUniqueDeterministicId`
```cpp
virtual FName GetUniqueDeterministicId() const override;
```
* **Specifiers:** C++ interface override.
* **Parameters:** None.
* **Returns:** `DevelopmentName`.
* **Behavior:** Uses the development identifier as the item's deterministic identifier. Distinct items requiring distinct stable IDs must supply appropriate names or override this method.

## Lifecycle & Usage Notes

The class is abstract, so create a concrete subclass rather than a base instance. Storage owns valid items through `TStrongObjectPtr`; items can be stored in either an existing/static collection or instantiated by the dynamic loader. The base save/load hooks are no-ops apart from the two predicates and ID getter, so custom pre/post serialization work belongs in overrides.

## Related
* [Item Storage](limen-storage-system-item-storage.md)
* [Quick Start](limen-storage-quickstart-item-storage.md)