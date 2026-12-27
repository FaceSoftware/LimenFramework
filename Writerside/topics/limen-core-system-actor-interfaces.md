# Actor Interfaces

 | |
 :--- | :--- |
 **Module** | `LimenCore` |
 **Entry Point** | `ILimenToggle`, `ILimenAnimatedActor` |
 **Dependencies** | `LimenCore`, `Core`, `CoreUObject`, `Engine` |

## Overview & Problem Solved

These interfaces let a caller drive an object without knowing its class:

* `ILimenToggle` turns something on or off, such as a trap or device.
* `ILimenAnimatedActor` asks something to play its animation.

Their functions are `BlueprintImplementableEvent`, so the behavior is written in **Blueprint**. For C++ implementations, declare your own interface with `BlueprintNativeEvent`. For name-based messages with many listeners, see [Command](limen-core-quickstart-command.md).

## Architecture & Key Components

Each interface is a pair: a `U` class for reflection and an `I` class holding the events. Neither has stored state or default behavior; the `.cpp` files are empty.

 Type | Role |
 :--- | :--- |
 `ULimenToggle` / `ILimenToggle` | `TurnOn(Controller, Instigator)` and `TurnOff(Controller, Instigator)`. `BlueprintType`, `Blueprintable`. |
 `ULimenAnimatedActor` / `ILimenAnimatedActor` | `PlayAnimation()`. |

## Lifecycle & Data Flow

1. **Initialization:** Add the interface to a Blueprint in **Class Settings** and implement its events.
2. **Runtime Execution:** C++ callers verify that the object implements the interface, then call the generated `Execute_` function. Blueprint callers use the interface message node.
3. **Teardown:** None. The interfaces own nothing.

## Decoupling & Extension Points

Any `UObject` class that implements the interface in Blueprint can be targeted. The `Controller` and `Instigator` arguments of the toggle are optional context and may be `nullptr`.

## Limitations & Edge Cases

* **C++ classes cannot implement the events.** `BlueprintImplementableEvent` has no `_Implementation` function. A Blueprint subclass must supply the body.
* Call through `Execute_TurnOn`, `Execute_TurnOff`, or `Execute_PlayAnimation`. Calling the member function directly on an interface pointer asserts.
* `Cast<ILimenToggle>` returns `nullptr` for an interface added only in Blueprint. Use `Implements<ULimenToggle>()`.
* **`ULimenAnimatedActor` is not exported.** `ILimenAnimatedActor` has `LIMENCORE_API` but the `U` class does not. From another module, referencing `ULimenAnimatedActor::StaticClass()` (including `Implements<ULimenAnimatedActor>()`, or deriving a C++ class from the interface) is expected to fail at link time. <!-- TODO: verify link behavior by compiling from a consumer module -->
* `ULimenAnimatedActor` is declared with a bare `UINTERFACE()`, unlike `ULimenToggle`. <!-- TODO: verify that it can be added to a Blueprint in Class Settings -->
* There is no query for the on/off state and no animation completion callback.
* Calls are local and not replicated.

## Related

* [Quick Start: Actor Interfaces](limen-core-quickstart-actor-interfaces.md)
* [Module Overview](limen-core-module-overview.md)
