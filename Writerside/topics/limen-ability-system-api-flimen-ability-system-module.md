# FLimenAbilitySystemModule

 | |
 :--- | :--- |
 **Module** | `LimenAbilitySystem` |
 **Header** | `#include "LimenAbilitySystem.h"` |
 **Inherits** | `IModuleInterface` |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenAbilitySystemModule` is the Unreal module entry point registered for the `LimenAbilitySystem` runtime module. It provides startup and shutdown hooks but does not own abilities, attributes, or gameplay services; those are created from `ULimenAbilityComponent` instances.

The implementation of both hooks is empty. The module performs no manual subsystem, console command, or delegate registration in these methods.

## Properties

This class declares no public or protected properties.

## Functions

### `StartupModule`

```cpp
virtual void StartupModule() override;
```
* **Specifiers:** `C++ only`
* **Behavior:** Empty implementation; module startup does not register additional services.

### `ShutdownModule`

```cpp
virtual void ShutdownModule() override;
```
* **Specifiers:** `C++ only`
* **Behavior:** Empty implementation; module shutdown performs no additional cleanup.

## Lifecycle & Usage Notes

Unreal's module manager invokes these hooks as the module loads and unloads. Game code should acquire the ability component from its actor instead of expecting this module object to act as a manager or subsystem.

## Related
* [Module Overview](limen-ability-system-overview.md)
* [Ability Component System](limen-ability-system-system-ability-component.md)
* [Quick Start: Ability Component](limen-ability-system-quickstart-ability-component.md)