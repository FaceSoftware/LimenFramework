# ULimenLocalPlayerStorageSubsystem

| |
:--- | :--- |
**Module** | `LimenStorage` |
**Header** | `#include "LimenStorageSubsystem.h"` |
**Inherits** | `ULocalPlayerSubsystem`, `FLimenStorageSubsystem` |
**Reflection** | `UCLASS(Abstract)` |

## Purpose & Role

`ULimenLocalPlayerStorageSubsystem` adapts `FLimenStorageSubsystem` to a local player's engine-managed lifetime. Derive a concrete subclass when each local player should have a distinct storage instance. It reuses the save subsystem owned by the player's game instance and passes itself as the storage context.

## Functions

### `Initialize`
```cpp
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
```
* **Specifiers:** C++ subsystem override.
* **Parameters:** `Collection` — Engine subsystem collection supplied during subsystem initialization. The implementation does not use it to initialize the save dependency.
* **Returns:** Nothing.
* **Behavior:** Calls `ULocalPlayerSubsystem::Initialize`, obtains the local player through `GetLocalPlayerChecked()`, checks that its game instance exists, obtains that game instance's `ULimenSaveSubsystem`, checks that it exists, and calls `InitializeStorage` with the save subsystem and `this` as context. If no explicit `SaveDataName` was configured, it builds the slot name from this subsystem's class path and adds `_User<id>` for a non-primary valid platform user, or `_Player<index>` for a secondary player when the platform user ID is invalid. The checked accessors assert rather than gracefully returning when required owners are missing.

### `Deinitialize`
```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** C++ subsystem override.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass deinitialization and then `DeinitializeStorage`, which saves the current collection and releases storage references.

### `HasSavedData`
```cpp
virtual bool HasSavedData() const override;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Storage Subsystem")`; C++ override.
* **Parameters:** None.
* **Returns:** Whether initialization found a valid existing storage save container.
* **Behavior:** Forwards to `FLimenStorageSubsystem::HasSavedData()`.

## Lifecycle & Usage Notes

The engine owns this subsystem for a local player and invokes its lifecycle methods. A concrete non-abstract subclass is needed for engine discovery. Initialization has hard check requirements for the local player, game instance, and game-instance save subsystem; it does not gracefully handle any of those references being unavailable. Unless a derived class sets `SaveDataName` first, the default slot name uses the context class path and distinguishes secondary local players with a platform-user or player-index suffix; the primary local player uses the unsuffixed name.

## Related
* [Item Storage](limen-storage-system-item-storage.md)
* [Quick Start](limen-storage-quickstart-item-storage.md)
* [`FLimenStorageSubsystem`](limen-storage-api-flimen-storage-subsystem.md)