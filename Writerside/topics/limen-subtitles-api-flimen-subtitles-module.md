# FLimenSubtitlesModule

| |
:--- | :--- |
**Module** | `LimenSubtitles` |
**Header** | `#include "LimenSubtitles.h"` |
**Inherits** | `IModuleInterface` |
**Reflection** | Plain C++ |

## Purpose & Role

`FLimenSubtitlesModule` is the Unreal module interface implementation registered for the `LimenSubtitles` module. Its `StartupModule` and `ShutdownModule` methods are currently empty, so the module class does not register services, create runtime objects, or perform cleanup. Runtime subtitle behavior is owned by the world subsystem and widgets rather than this interface.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| — | — | — | — | The module interface declares no properties. |

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty implementation; no startup actions are performed.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty implementation; no module-level cleanup is performed.

## Lifecycle & Usage Notes

Unreal's module manager invokes these methods as the module is loaded and shut down. `IMPLEMENT_MODULE(FLimenSubtitlesModule, LimenSubtitles)` registers the class as the implementation. This type does not need to be instantiated or called directly by game code.

## Related
* [Module Overview](limen-subtitles-overview.md)