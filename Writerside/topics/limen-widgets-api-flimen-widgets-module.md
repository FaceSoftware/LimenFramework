# FLimenWidgetsModule

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "LimenWidgets.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenWidgetsModule` is the Unreal module entry point for the `LimenWidgets` runtime module. It provides the standard startup and shutdown hooks but does not register services, settings, subsystems, commands, or global widget state. Widget instances remain owned by the UI code that creates them.

## Properties

This module class declares no properties.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ only
* **Behavior:** The implementation is empty; it performs no widget registration or initialization.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ only
* **Behavior:** The implementation is empty; there is no module-owned runtime state to release.

## Lifecycle & Usage Notes

Unreal's module manager instantiates this class as the `LimenWidgets` module starts and invokes its startup/shutdown callbacks. Application code normally does not instantiate or call it directly.

## Related
* [Module Overview](limen-widgets-overview.md)