# FProceduralMapsModule

 | |
 :--- | :--- |
 **Module** | `ProceduralMaps` |
 **Header** | `#include "ProceduralMaps.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FProceduralMapsModule` is the Unreal module interface implementation registered for the `ProceduralMaps` runtime module. It provides the module startup and shutdown entry points, but the current implementation performs no module-specific setup or teardown. It does not create a subsystem, register a command, or initiate map generation; map work begins when client code creates and uses a builder or algorithm.

The same public header declares the `LogLimenProceduralGeneration` log category. The category is defined inline there, but this module's implementation files do not emit log messages through it.

## Properties

This class declares no public or protected properties.

## Functions

### `StartupModule`
```cpp
virtual void StartupModule() override;
```
* **Specifiers:** C++ only; `IModuleInterface` override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** The implementation is empty. Loading the module does not initialize map state or create a manager/subsystem.

### `ShutdownModule`
```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** C++ only; `IModuleInterface` override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** The implementation is empty; module-specific resources are not released here because this module does not initialize any in these hooks.

## Lifecycle & Usage Notes

Unreal loads the module according to the plugin/module descriptor and invokes these hooks. Map lifecycle is owned by individual `ALimenProceduralMapBuilder` instances; consumers should not expect module startup to create one or register map assets. `ProceduralMaps.h` also exposes `LogLimenProceduralGeneration` as a log category for client code, although the module itself currently writes no messages to it.

## Related
* [ProceduralMaps Module Overview](procedural-maps-overview.md)
* [Map Lifecycle](procedural-maps-system-map-lifecycle.md)