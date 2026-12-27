# ILimenSaveObjectInterface

 | |
 :--- | :--- |
 **Module** | `LimenSaveSystem` |
 **Header** | `#include "Interfaces/LimenSaveObjectInterface.h"` |
 **Inherits** | None (native interface paired with `ULimenSaveObjectInterface`) |
 **Reflection** | `UINTERFACE()` wrapper; native C++ interface |

## Purpose & Role

`ILimenSaveObjectInterface` defines the contract for an actor or `UObject` whose save-game properties can be captured in a `FActorSaveData` or `FObjectSaveData`. It supplies pre/post serialization hooks and the deterministic `FName` used by game code to identify a saveable instance. Implement the contract on each type that should participate in this record workflow.

The interface does not own save records or choose which objects to collect. In particular, record capture invokes the pre/post-save hooks and reads the deterministic ID, but the module does not automatically call `ShouldSaveData()` or `ShouldLoadData()` to decide whether an object is included.

## Properties

This interface declares no properties.

## Functions

### `ShouldSaveData`
```cpp
virtual bool ShouldSaveData() const = 0;
```
* **Specifiers:** C++ only; pure virtual.
* **Parameters:** None.
* **Returns:** A boolean decision supplied by the implementing type.
* **Behavior:** Declares an eligibility query. The save-record implementation does not call it automatically; collection code must decide whether to use it.

### `ShouldLoadData`
```cpp
virtual bool ShouldLoadData() const = 0;
```
* **Specifiers:** C++ only; pure virtual.
* **Parameters:** None.
* **Returns:** A boolean decision supplied by the implementing type.
* **Behavior:** Declares a load-eligibility query. The record's `LoadData` methods do not call it automatically.

### `PreDataSaved`
```cpp
virtual void PreDataSaved() = 0;
```
* **Specifiers:** C++ only; pure virtual.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Called by the actor/object record immediately before serializing the target's `SaveGame` properties. Use it to prepare state for serialization.

### `PostDataSaved`
```cpp
virtual void PostDataSaved() = 0;
```
* **Specifiers:** C++ only; pure virtual.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Called after the save record has serialized properties and captured its identity/metadata.

### `PreDataLoaded`
```cpp
virtual void PreDataLoaded() = 0;
```
* **Specifiers:** C++ only; pure virtual.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Called immediately before the record serializes stored bytes into the target object.

### `PostDataLoaded`
```cpp
virtual void PostDataLoaded() = 0;
```
* **Specifiers:** C++ only; pure virtual.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Called after saved bytes have been applied. For `FObjectSaveData`, an archive error returns before this hook; the actor record's implementation calls it after serialization.

### `GetUniqueDeterministicId`
```cpp
virtual FName GetUniqueDeterministicId() const = 0;
```
* **Specifiers:** C++ only; pure virtual.
* **Parameters:** None.
* **Returns:** The stable identifier selected by the implementation.
* **Behavior:** The actor and object record capture paths store this value. `ULimenSaveData` uses actor-record IDs to replace an existing actor record with the same ID; object records are appended without de-duplication.

## Lifecycle & Usage Notes

All seven methods are pure virtual and must be implemented by a native C++ class. The pre/post hooks bracket record serialization; they are not called by synchronous/asynchronous slot persistence itself. Record constructors and `SaveObjectData` expect valid interface implementations and use `check` rather than returning an error for an invalid save target.

## Related
* [Object and Actor Serialization](limen-save-system-system-object-serialization.md)
* [Quick Start](limen-save-system-quickstart-object-serialization.md)
* [`ULimenSaveObjectInterface` API Reference](limen-save-system-api-ulimen-save-object-interface.md)