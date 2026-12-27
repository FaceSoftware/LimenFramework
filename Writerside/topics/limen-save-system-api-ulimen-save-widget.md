# ULimenSaveWidget

 | |
 :--- | :--- |
 **Module** | `LimenSaveSystem` |
 **Header** | `#include "Widgets/LimenSaveWidget.h"` |
 **Inherits** | `ULimenWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenSaveWidget` is the widget extension point used by `ULimenSaveSubsystem` to present asynchronous save activity. Configure a subclass through `ULimenSaveSystemDeveloperSettings::SaveWidgetClass`; the subsystem creates and strongly retains the selected instance. The widget class declares Blueprint implementation events for the start and completion of an asynchronous save.

The type does not perform slot I/O or capture records. Its `SaveStarted` and `SaveFinished` events are called by the subsystem's async-save flow, not by synchronous save operations or the async-load completion path.

## Properties

This class declares no properties.

## Functions

### `SaveStarted`
```cpp
void SaveStarted();
```
* **Specifiers:** `UFUNCTION(BlueprintImplementableEvent)`; protected.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Blueprint hook invoked by `ULimenSaveSubsystem` after it begins an asynchronous save and shows the widget. Implement it to react to the start of saving.

### `SaveFinished`
```cpp
void SaveFinished();
```
* **Specifiers:** `UFUNCTION(BlueprintImplementableEvent)`; protected.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Blueprint hook invoked when the asynchronous save callback is handled, before the subsystem hides the widget. The hook is invoked on both successful and failed save completion; inspect subsystem state notifications if the result is needed.

## Lifecycle & Usage Notes

The subsystem creates the configured widget during its `Initialize`, binds to its animation-finished delegate, and holds it through a `TStrongObjectPtr`. On subsystem deinitialization it removes that binding, hides/removes the widget, and releases the strong reference. The widget declares `ULimenSaveSubsystem` as a friend so the subsystem can invoke its protected Blueprint events. Implement the events in a Blueprint subclass; do not rely on the widget to start or complete a save itself.

## Related
* [Save Indicator](limen-save-system-system-save-indicator.md)
* [Quick Start](limen-save-system-quickstart-save-indicator.md)
* [`ULimenSaveSystemDeveloperSettings` API Reference](limen-save-system-api-ulimen-save-system-developer-settings.md)
* [`ULimenSaveSubsystem` API Reference](limen-save-system-api-ulimen-save-subsystem.md)