# FLimenNotificationsModule

 | |
 :--- | :--- |
 **Module** | `LimenNotifications` |
 **Header** | `#include "LimenNotifications.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ module interface |

## Purpose & Role

`FLimenNotificationsModule` is the Unreal module interface registered for the `LimenNotifications` module. Unreal's module manager invokes its startup and shutdown hooks when loading and unloading the module. The current implementation does no module-specific setup or teardown; notification queue and widget behavior are owned by their respective runtime types.

## Properties

This class declares no properties or member variables.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override of `IModuleInterface::StartupModule`.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Called by the module system when `LimenNotifications` loads. Its implementation is empty.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override of `IModuleInterface::ShutdownModule`.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Called by the module system when `LimenNotifications` unloads. Its implementation is empty.

## Lifecycle & Usage Notes

The module is registered through `IMPLEMENT_MODULE(FLimenNotificationsModule, LimenNotifications)`. Gameplay code should use the notification component and data types rather than calling these lifecycle hooks directly.

## Related
* [Module Overview](limen-notifications-overview.md)