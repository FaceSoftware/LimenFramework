# ULimenStorageSaveData

| |
:--- | :--- |
**Module** | `LimenStorage` |
**Header** | `#include "LimenStorageSaveData.h"` |
**Inherits** | `ULimenSaveData` |
**Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenStorageSaveData` is the LimenStorage-specific save-game object supplied to `ULimenSaveSubsystem`. The storage implementation loads it from its configured slot and creates a fresh instance when producing a save. It declares no additional fields or methods; the object-record representation and serialization behavior are inherited from `ULimenSaveData` and are not reimplemented in this class.

## Lifecycle & Usage Notes

`FLimenStorageSubsystem` retains the active save-data object with a strong UObject reference, generates a new container during each save pass, and passes it with the storage slot name to the save subsystem. The class's `.cpp` contains no additional behavior. In normal use, let a storage subsystem create and manage the container rather than keeping a separate manually-created copy.

## Related
* [Item Storage](limen-storage-system-item-storage.md)
* [Quick Start](limen-storage-quickstart-item-storage.md)
* [`FLimenStorageSubsystem`](limen-storage-api-flimen-storage-subsystem.md)