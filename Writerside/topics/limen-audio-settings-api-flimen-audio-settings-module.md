# FLimenAudioSettingsModule

 | |
 :--- | :--- |
 **Module** | `LimenAudioSettings` |
 **Header** | `#include "LimenAudioSettings.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenAudioSettingsModule` is the Unreal module interface implementation registered for the `LimenAudioSettings` runtime module. It provides the standard startup and shutdown hooks. This module does not perform manual registration or other work in either hook; subsystem and setting behavior is implemented by the corresponding UObject types.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** `C++ only` override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty implementation; performs no startup initialization.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** `C++ only` override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty implementation; performs no shutdown cleanup.

## Lifecycle & Usage Notes

Unreal's module manager invokes these hooks as the module is loaded and unloaded. `IMPLEMENT_MODULE(FLimenAudioSettingsModule, LimenAudioSettings)` binds the class to this module name. There are no class-owned properties or delegates.

## Related
* [Module Overview](limen-audio-settings-overview.md)