# FLimenSoftObjectPtr

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "UObject/LimenSoftObjectPtr.h"` |
| **Inherits** | Plain reflected struct |
| **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FLimenSoftObjectPtr` combines a Blueprint-editable soft asset path with an optional strong object reference after loading. It supports asynchronous or synchronous loading, typed casting, and explicit release of the strong reference. Use it when an asset should remain soft until requested but must stay alive after load while this wrapper retains its hard reference.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `SoftPtr` | `TSoftObjectPtr<UObject>` | Null soft path | Protected `UPROPERTY(EditAnywhere, BlueprintReadWrite)` | Asset path to load. |
| `StrongPtr` | `TStrongObjectPtr<UObject>` | Empty | Protected C++ member | Keeps loaded object alive until reset/destruction. |

## Functions

### `LoadAsync`
```cpp
void LoadAsync();
template<typename T> void LoadAsync(const TFunction<void(T*)>& Callback);
```
* **Specifiers:** C++ methods; templated callback overload.
* **Parameters:** Optional callback receives object cast to `T`, or null on cast failure.
* **Returns:** None.
* **Behavior:** Returns immediately for null soft path. Otherwise starts a soft-object async load; callback captures `this`, casts loaded object, invokes callback if bound, then stores it as `StrongPtr`. The no-argument overload supplies an empty UObject callback.

### `LoadSynchronous`
```cpp
template<typename T> T* LoadSynchronous();
void LoadSynchronous();
```
* **Specifiers:** C++ methods.
* **Parameters:** Typed overload selects expected object type.
* **Returns:** Typed overload returns cast object or null; void overload returns nothing.
* **Behavior:** Loads from `SoftPtr`, stores returned UObject in `StrongPtr`, and optionally casts to `T`.

### `ReleaseHardRef`
```cpp
void ReleaseHardRef();
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Resets the strong pointer; the asset can be collected if no other strong references remain.

### `operator T` / `Get`
```cpp
template<typename T> operator T();
template<typename T> T* Get();
```
* **Specifiers:** C++ template conversion and accessor.
* **Parameters:** Expected UObject type.
* **Returns:** Cast of the currently held strong object; null if not loaded or type mismatch.
* **Behavior:** Reads `StrongPtr` only; it does not initiate a load.

### `IsValid` / `IsNull` / `SoftObjectPtr`
```cpp
bool IsValid() const;
bool IsNull() const;
TSoftObjectPtr<UObject> SoftObjectPtr() const;
```
* **Specifiers:** C++ accessors.
* **Parameters:** None.
* **Returns:** Whether strong object exists; whether soft path is unset; or a copy of the soft pointer.
* **Behavior:** These inspect/return stored state and never load the asset.

## Lifecycle & Usage Notes

The asynchronous callback captures the wrapper's `this` pointer and has no built-in cancellation; keep the wrapper alive and unmoved until completion. The strong reference is assigned after the callback executes. `IsNull()` refers to the path, not whether the object is already loaded; `IsValid()` refers to the held strong object. These methods are C++ only despite the struct being BlueprintType; only the soft property is exposed.

## Related
* [Core Utilities](limen-core-system-core-utilities.md)
* [Quick Start](limen-core-quickstart-core-utilities.md)