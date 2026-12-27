# ULimenSaveSystemDeveloperSettings

 | |
 :--- | :--- |
 **Module** | `LimenSaveSystem` |
 **Header** | `#include "DeveloperSettings/LimenSaveSystemDeveloperSettings.h"` |
 **Inherits** | `UDeveloperSettings` |
 **Reflection** | `UCLASS(Config="Limen")` |

## Purpose & Role

`ULimenSaveSystemDeveloperSettings` provides the project-level class setting used to select the save indicator widget. The save subsystem reads its default settings object during `Initialize`; if a widget class is configured, it creates and retains that widget for asynchronous save presentation. Leaving the setting unset means the subsystem does not create a save widget.

The settings section is registered under the `Game` category with the section name `Limen - Save System`. This type configures presentation only; it does not select save slots or change record serialization.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `SaveWidgetClass` | `TSubclassOf<ULimenSaveWidget>` | Unset/null | `EditAnywhere, Config` | Widget class the subsystem creates to display save progress. The class must be compatible with `ULimenSaveWidget`. |

## Functions

### `ULimenSaveSystemDeveloperSettings`
```cpp
ULimenSaveSystemDeveloperSettings();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** A settings object.
* **Behavior:** Sets `CategoryName` to `Game` and `SectionName` to `Limen - Save System`. It does not assign a default to `SaveWidgetClass`.

## Lifecycle & Usage Notes

Set `SaveWidgetClass` in the Limen save-system project settings or corresponding `Limen` config before the game instance subsystem initializes. `ULimenSaveSubsystem::Initialize` reads the class once to create the widget; changing the setting later does not recreate the current subsystem's widget.

## Related
* [Save Indicator](limen-save-system-system-save-indicator.md)
* [Quick Start](limen-save-system-quickstart-save-indicator.md)
* [`ULimenSaveWidget` API Reference](limen-save-system-api-ulimen-save-widget.md)
* [`ULimenSaveSubsystem` API Reference](limen-save-system-api-ulimen-save-subsystem.md)