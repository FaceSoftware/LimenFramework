# Command

 | |
 :--- | :--- |
 **Module** | `LimenCore` |
 **Entry Point** | `ULimenCommandComponent` |
 **Dependencies** | `LimenCore`, `Core`, `CoreUObject`, `Engine` |

## Overview & Problem Solved

The command component is a small message relay on an actor. A sender supplies a command name, a list of `FName` arguments, and a requestor object. Every bound listener receives them. The sender does not need to know the receiving class.

Use it for data-driven triggers, such as a lever that sends `Open` to a door. Prefer a direct call or an interface when the receiver is known or a return value is needed.

## Architecture & Key Components

The component has one delegate and no command registry, queue, validation, or history. Listeners filter by name themselves.

 Type | Role |
 :--- | :--- |
 `ULimenCommandComponent` | Broadcasts commands while the component is active. |
 `FCommandRequest` | Dynamic multicast delegate: `Command`, `Args`, `Requestor`. |

## Lifecycle & Data Flow

1. **Initialization:** The constructor sets `bAutoActivate = true` and enables component ticking.
2. **Runtime Execution:** `ExecuteCommand()` checks `IsActive()`. If active, it broadcasts `OnCommandRequested` synchronously. Otherwise the command is dropped with no log or return value. The single-argument overload wraps the `FName` in an array and calls the array version.
3. **Teardown:** There is no custom teardown. `Deactivate()` mutes the component until it is activated again.

## Decoupling & Extension Points

* `OnCommandRequested` is `BlueprintAssignable`.
* Activation works as an on/off gate (`Activate()`, `Deactivate()`).
* `ExecuteCommand()` is not virtual. Add behavior through listeners.

## Limitations & Edge Cases

* **No replication.** A command stays on the machine that issued it. Send your own RPC first if the server must handle it.
* A command sent before the component is activated is silently lost.
* Delegate order between listeners is not a guarantee to depend on.
* `Command` and `Args` are `FName`, so comparisons ignore case.
* `Requestor` may be `nullptr`. Listeners must check it.
* The single-argument overload is C++ only. Passing bare braces such as `{}` can be ambiguous between the two overloads, so write `TArray<FName>{}` or `FName(TEXT("Key"))`.
* Ticking is enabled although the component overrides no tick function.
* Use from the game thread only; the broadcast has no synchronization.

## Related

* [Quick Start: Command](limen-core-quickstart-command.md)
* [Module Overview](limen-core-module-overview.md)
