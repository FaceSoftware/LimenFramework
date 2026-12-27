# ULimenKeyBindDeveloperSettings

 | |
 :--- | :--- |
 **Module** | `LimenKeyBindSettings` |
 **Header** | `#include "Developer/LimenKeyBindDeveloperSettings.h"` |
 **Inherits** | `ULimenModularSettingsSubsystemDeveloperSettings` |
 **Reflection** | `UCLASS(Config="Limen")` |

## Purpose & Role

This project developer-settings type configures which Enhanced Input Mapping Context belongs to each player-controller class and pawn class. The runtime key-bind subsystem reads these maps to create its own runtime context copies and use class-based context selection. It also supplies the settings section label displayed in Project Settings.

Use the Project Settings section **Limen - Key Bind Settings** to configure the maps and inherited modular-settings options. The class does not itself load or apply the configured contexts.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `PlayerMappingContexts` | `TMap<TSoftClassPtr<APlayerController>, TSoftObjectPtr<UInputMappingContext>>` | Empty map | `EditDefaultsOnly, Config` | Associates a controller class with a soft reference to its mapping context. |
 `PawnMappingContexts` | `TMap<TSoftClassPtr<APawn>, TSoftObjectPtr<UInputMappingContext>>` | Empty map | `EditDefaultsOnly, Config` | Associates a pawn class with a soft reference to its mapping context. |

## Functions

### `ULimenKeyBindDeveloperSettings`
```cpp
ULimenKeyBindDeveloperSettings();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets the inherited settings section name to `Limen - Key Bind Settings`.

### `GetAllInputMappingContexts`
```cpp
TArray<TSoftObjectPtr<UInputMappingContext>> GetAllInputMappingContexts() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A new array containing the soft mapping-context references from both maps.
* **Behavior:** Copies the pawn-map values first, appends the player-map values, and returns the combined array. It does not load the soft references or deduplicate repeated contexts.

## Lifecycle & Usage Notes

The base class contributes additional configuration used by `ULimenKeyBindSubsystem`, including whether that subsystem is enabled, editor saving, and extra setting classes. Runtime context loading is performed by that subsystem, not by this settings object. The context maps use soft references, and a configured context that fails to load is logged and skipped by the runtime subsystem.

## Related
* [Input Mapping Contexts System](limen-key-bind-settings-system-mapping-contexts.md)
* [Input Mapping Contexts Quick Start](limen-key-bind-settings-quickstart-mapping-contexts.md)
* [Key Bindings System](limen-key-bind-settings-system-key-bindings.md)