# FLimenStorageModule

| |
:--- | :--- |
**Module** | `LimenStorage` |
**Header** | `#include "LimenStorage.h"` |
**Inherits** | `IModuleInterface` |
**Reflection** | Plain C++ |

## Purpose & Role

`FLimenStorageModule` is the Unreal module entry point for LimenStorage. The module manager constructs it when the module loads and invokes its startup and shutdown hooks. It currently performs no storage setup itself; storage lifetime and initialization are handled by the storage subsystem classes.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty. Loading LimenStorage does not create a storage instance or register additional services here.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** The implementation is empty; it releases no module-owned resources.

## Lifecycle & Usage Notes

Unreal's module manager owns this object and calls its hooks. Application code should acquire storage through a concrete subclass of [`ULimenGameInstanceStorageSubsystem`](limen-storage-api-ulimen-game-instance-storage-subsystem.md) or [`ULimenLocalPlayerStorageSubsystem`](limen-storage-api-ulimen-local-player-storage-subsystem.md), not instantiate the module class.

## Related
* [Item Storage](limen-storage-system-item-storage.md)
* [Quick Start](limen-storage-quickstart-item-storage.md)