# ULimenGameSaveData

 | |
 :--- | :--- |
 **Module** | `LimenGameSaves` |
 **Header** | `#include "SaveData/LimenGameSaveData.h"` |
 **Inherits** | `ULimenSaveData` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenGameSaveData` is the game-progress payload stored by `ULimenGameSaveSubsystem`. It extends the save-system base payload with the serialized records generated from configured `ULimenSavesHandler` instances and the index of the level associated with the save. The game-save subsystem creates this type when it begins a save and loads it from its configured slot; consumers normally query it through `ULimenGameSaveSubsystem::GetCurrentGameSaveData()` rather than creating it directly.

The type contains data only: its implementation file defines no additional behavior. The owning subsystem supplies the level index and handler records before persistence. `FObjectSaveData` is provided by the save-system dependency and is not defined by this module.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `StoredSaveHandlers` | `TArray<FObjectSaveData>` | Empty array | `UPROPERTY(SaveGame)` | Serialized save records for the configured handlers. During save, the subsystem replaces the array with records made from the handler objects it instantiated. During load, it visits these records to reconstruct each handler. |
| `GameLevelIndex` | `int32` | No explicit C++ member initializer | `UPROPERTY(SaveGame)` | Index of the level associated with this payload. The subsystem assigns it from the current save world's level index before saving. |

## Lifecycle & Usage Notes

The subsystem holds the active payload with a strong object pointer while it is in use. A failed asynchronous save can restore the previously held payload. A successfully loaded object becomes the current payload; if the slot cannot be loaded, the subsystem clears its loaded-data status. The payload class itself does not validate handler records or interpret the level index.

Retrieve the active payload through the subsystem when a game instance is available:

```cpp
if (const ULimenGameSaveSubsystem* SaveSubsystem =
        GetGameInstance()->GetSubsystem<ULimenGameSaveSubsystem>())
{
    const ULimenGameSaveData* SaveData = SaveSubsystem->GetCurrentGameSaveData();
    if (SaveData)
    {
        const int32 SavedLevelIndex = SaveData->GameLevelIndex;
    }
}
```

`GetCurrentGameSaveData()` can return `nullptr` before a payload has been loaded or created. The properties are marked `SaveGame`; no additional methods or delegates are declared by this type.

## Related
* [Game Save Subsystem](limen-game-saves-system-save-subsystem.md)
* [Quick Start: Game Save Subsystem](limen-game-saves-quickstart-save-subsystem.md)