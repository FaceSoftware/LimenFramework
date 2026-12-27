# Async Initialization

 | |
 :--- | :--- |
 **Module** | `LimenLevelTransitions` |
 **Entry Point** | `ILimenAsyncInitializer` (polled by the active loading screen backend) |
 **Dependencies** | `Core`, `CoreUObject`, `Engine` |

## Overview & Problem Solved

A map can finish loading before the gameplay on it is ready, for example while data is being generated or prepared on another thread. `ILimenAsyncInitializer` lets such an object say "not yet", so the loading screen stays up until it is done.

There is no registration call, manager or completion event. The backend finds implementers in the world and asks each one.

Use it for work that must finish before the player sees the map. For work that can finish after the screen closes, do not implement it: every working object delays the transition.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenAsyncInitializer`](limen-level-transitions-api-ulimen-async-initializer.md) | `UINTERFACE` type used for `Implements<>` checks. |
 [`ILimenAsyncInitializer`](limen-level-transitions-api-ilimen-async-initializer.md) | Native interface with one query, `IsWorking()`. |
 [Loading Screens](limen-level-transitions-system-loading-screen.md) backends | The only consumers of the interface in this module. |

```cpp
UFUNCTION(BlueprintNativeEvent, Category="Limen|Level Transitions")
bool IsWorking() const;

virtual bool IsWorking_Implementation() const = 0;
```

`true` means work is still in progress. C++ implementers must override `IsWorking_Implementation`. Callers use `ILimenAsyncInitializer::Execute_IsWorking(Object)`.

<!-- TODO: verify Blueprint classes can add this interface; UINTERFACE() does not declare Blueprintable -->
<!-- TODO: verify other modules can use Cast<ILimenAsyncInitializer> or Implements<ULimenAsyncInitializer>; ULimenAsyncInitializer has neither MinimalAPI nor an API macro -->

## Lifecycle & Data Flow

1. **Initialization:** none. An object takes part as soon as it exists in the game instance's current world.
2. **Runtime Execution:** the backend scans the world:
   1. Iterate all actors with `TActorIterator<AActor>`, skipping invalid ones and ones being destroyed.
   2. If the actor implements the interface and reports working, stop and report "pending".
   3. Otherwise check each of its components that is valid, **registered** and implements the interface.
   4. If nothing reports working, the world is ready.
3. **Teardown:** nothing to release. A destroyed actor or component stops blocking automatically.

The scan returns at the first working object, so not every implementer is asked on every pass.

### When Each Backend Polls

 Aspect | MoviePlayer (default) | Lyra-like |
 :--- | :--- | :--- |
 Driven by | Slate `OnPreTick` | The liaison's `Tick` |
 Polling starts | After `LoadMap` returns and, in non-editor builds, remaining PSOs reach `0` | Once preloading has ended and, in non-editor builds, PSOs reach `0`. It does not wait for the minimum display time. |
 Engine ticking while waiting | **No** (`bAllowEngineTick = false`) | Yes |
 Objects that start working later | Ignored once completion has been signaled | Hold the screen again until it is hidden, but completion is not broadcast a second time |
 After everything is done | Broadcasts `OnLoadingCompleted`, then applies the behaviour and minimum time rules | Broadcasts `OnLoadingCompleted`, then applies the behaviour, minimum time and post-completion time rules |

### The MoviePlayer Constraint

With the default backend, the engine does not tick while the screen waits. `IsWorking()` is still polled, but work that needs a world tick to advance cannot finish:

* actor and component `Tick`,
* world timers (`FTimerManager`),
* latent Blueprint actions such as **Delay**.

If `IsWorking()` depends on one of these, the loading screen never closes. Finish the work synchronously or on a background thread that sets a thread-safe flag, or select the Lyra-like backend. Be equally careful with work that has to call back onto the game thread. <!-- TODO: verify which game thread task queues and async load callbacks are still processed during MoviePlayer's wait loop -->

## Decoupling & Extension Points

* Implementers depend only on the interface. They do not need a reference to the subsystem or backend.
* Both actors and actor components can implement it, so you can add readiness to an existing actor by attaching a component.
* A custom `ULimenLoadingScreenLiaison` does **not** get this behavior for free. The scan is a file-local helper in the module, so your backend must do its own polling.

## Limitations & Edge Cases

* **Only actors and actor components.** Subsystems, widgets, data assets and other `UObject` types are never asked.
* **One world.** Only the current world of the game instance is scanned.
* **No timeout.** An object that keeps returning `true` blocks forever.
* **No progress value.** The interface is a yes/no query.
* **Only during transitions.** Nothing polls it outside a loading screen, or when the subsystem does not exist (dedicated servers, commandlets, or loading screens disabled). Gameplay must not depend on `IsWorking()` being called.
* **Cost.** Each pass can walk every actor and its components, and it repeats while waiting. Keep `IsWorking()` cheap.
* **Threading.** The query runs on the game thread. State written by worker threads must be thread-safe.
* **Dismiss input does not override it.** Dismissable and persistent screens cannot be closed while an object is still working.

## Related

* [Quick Start: Async Initialization](limen-level-transitions-quickstart-async-initialization.md)
* [Loading Screens](limen-level-transitions-system-loading-screen.md)
* [Module Overview](limen-level-transitions-overview.md)
