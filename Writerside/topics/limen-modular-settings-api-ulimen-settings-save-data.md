# ULimenSettingsSaveData

 | |
 :--- | :--- |
 **Module** | `LimenModularSettings` |
 **Header** | `#include "SaveData/LimenSettingsSaveData.h"` |
 **Inherits** | `ULimenStorageSaveData` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenSettingsSaveData` is the storage-save-data type declared for modular settings. It currently adds no properties or behavior to `ULimenStorageSaveData`; the header declares only a reflected subclass with an otherwise empty body.

## Lifecycle & Usage Notes

The class body contains only `GENERATED_BODY()`. Creation, serialization, and ownership behavior are inherited from the storage base; no additional module-local lifecycle code is present.

## Related
* [Settings Subsystem System](limen-modular-settings-system-settings-subsystem.md)
* [Quick Start: Settings Subsystem](limen-modular-settings-quickstart-settings-subsystem.md)
* [Module Overview](limen-modular-settings-overview.md)