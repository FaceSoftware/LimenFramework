# ULimenGameInstanceStorageSubsystem

| |
:--- | :--- |
**Module** | `LimenStorage` |
**Header** | `#include "LimenStorageSubsystem.h"` |
**Inherits** | `UGameInstanceSubsystem`, `FLimenStorageSubsystem` |
**Reflection** | `UCLASS(Abstract)` |

## Purpose & Role

`ULimenGameInstanceStorageSubsystem` adapts the plain C++ storage manager to the lifetime of a game instance. It is abstract, so a project derives a concrete subsystem class to provide a game-instance-scoped collection. The engine subsystem base supplies discovery and ownership; `FLimenStorageSubsystem` supplies item queries and persistence.

## Functions

### `Initialize`
```cpp
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
```
* **Specifiers:** C++ subsystem override.
* **Parameters:** `Collection` — Engine subsystem collection used to declare and initialize dependencies.
* **Returns:** Nothing.
* **Behavior:** Calls `UGameInstanceSubsystem::Initialize`, initializes the `ULimenSaveSubsystem` dependency through the collection, then calls `InitializeStorage` with that save subsystem and `this` as the context object. The context class is used to derive a default slot name when no explicit name is set.

### `Deinitialize`
```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** C++ subsystem override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass deinitialization and then `DeinitializeStorage`, which performs a final save pass and releases storage references.

### `HasSavedData`
```cpp
virtual bool HasSavedData() const override;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Storage Subsystem")`; C++ override.
* **Parameters:** None.
* **Returns:** Whether initialization found a valid existing storage save container.
* **Behavior:** Forwards to `FLimenStorageSubsystem::HasSavedData()`.

## Lifecycle & Usage Notes

The engine creates the subsystem for its game instance and invokes `Initialize`/`Deinitialize`. Derive a concrete non-abstract `UGameInstanceSubsystem` type from this class to make one available to the project. Storage is initialized only after the save-subsystem dependency is acquired; an empty configured save name is derived from this subsystem's class path.

## Related
* [Item Storage](limen-storage-system-item-storage.md)
* [Quick Start](limen-storage-quickstart-item-storage.md)
* [`FLimenStorageSubsystem`](limen-storage-api-flimen-storage-subsystem.md)