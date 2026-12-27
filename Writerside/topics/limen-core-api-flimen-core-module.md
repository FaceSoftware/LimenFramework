# FLimenCoreModule

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "LimenCore.h"` |
| **Inherits** | `IModuleInterface` |
| **Reflection** | Plain C++ module class |

## Purpose & Role

`FLimenCoreModule` is the Unreal module entry point. Startup maps the plugin shader directory to the `/LimenCore` virtual shader root and, in development automation-test builds, installs cleanup for Limen tests. Shutdown removes that test-end delegate. It is managed by Unreal's module manager and should not be instantiated by gameplay code.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `AutomationCleanupHandle` | `FDelegateHandle` | Default | Private, compiled only with `WITH_DEV_AUTOMATION_TESTS` | Handle for removing the registered automation test-end callback. |

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** `IModuleInterface` override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Maps `/LimenCore` to `ProjectPluginsDir/LimenFramework/LimenCore/Shaders`. With dev automation tests enabled, binds an `OnTestEndEvent` callback that, for test names starting `Limen.`, flushes rendering commands, collects garbage with keep flags, and flushes rendering again.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** `IModuleInterface` override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Removes the automation test-end delegate when that feature is compiled; otherwise performs no work.

## Lifecycle & Usage Notes

The module is loaded/unloaded through Unreal's module lifecycle (`IMPLEMENT_MODULE`). The shader mapping path is assembled from the project plugin directory and hard-coded `LimenFramework/LimenCore` subdirectories; projects installing the plugin under another folder layout should verify this mapping.

## Related
* [Core Utilities](limen-core-system-core-utilities.md)
* [Module Overview](limen-core-overview.md)