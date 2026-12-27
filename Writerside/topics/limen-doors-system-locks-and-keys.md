# Locks and Keys

| | |
| :--- | :--- |
| **Module** | `LimenDoors` |
| **Entry Point** | `ALimenLockDoor` (door integration), `ULimenLock` (standalone lock) |
| **Dependencies** | `LimenInteraction` (interactable components, item base class), `LimenNotifications` (unlock messages), `Engine` |

## Overview & Problem Solved

This system decides whether something may be operated, based on a keyword shared between a lock and a key:

* A **lock** (`ULimenLock`) is an actor component that stores a keyword and a locked flag.
* A **key** (`ALimenKey`) is an item that carries a keyword.
* A **lock door** (`ALimenLockDoor`) gives a door two sides, each with its own lock and handle.

Use `ALimenLockDoor` when the side a player stands on matters. Use `ULimenLock` on its own for drawers, chests, or any other actor that needs a keyword check. Use a plain `ALimenDoorBase` subclass when nothing needs locking.

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ULimenLock`](limen-doors-api-ulimen-lock.md) | Blueprint-spawnable component. Holds the keyword and state, validates attempts, and emits lock events. |
| [`ALimenKey`](limen-doors-api-alimen-key.md) | `ALimenItemBase` subclass with one `Keyword` property. It has no behavior beyond exposing that keyword. |
| [`ALimenLockDoor`](limen-doors-api-alimen-lock-door.md) | Abstract `ALimenDoorBase` subclass that owns `InsideLock` and `OutsideLock`, binds two handle interactions, and can refuse direct open requests. |
| `ULimenInteractableComponent` | From `LimenInteraction`. Tagged components act as the inside and outside handles. |
| `ULimenNotificationComponent` | Expected on the player's HUD to show the unlock result. |

The lock does not know about doors, and it takes a keyword (`FName`) instead of a key actor. How a player's key is found is left to the subclass through `GetKeyFromPlayer`.

### Lock data

| Member | Default | Access | Description |
| :--- | :--- | :--- | :--- |
| `Keyword` | `None` | `EditAnywhere`, `BlueprintReadOnly`; `SetKeyword` / `GetKeyword` | Value a key must match. |
| `bStartLocked` | `false` | `EditAnywhere`; C++ `SetStartLocked` | State applied in `BeginPlay`. |
| `bIsLocked` | `false` | Private; `IsLocked` / `SetLockedState` | Stored runtime state. |
| `bAutoActivate` | `true` | Component setting | An inactive lock reports unlocked. |

### Lock door configuration

| Property | Default | Editable | Description |
| :--- | :--- | :--- | :--- |
| `InsideLock`, `OutsideLock` | Default subobjects, auto-activated | `EditDefaultsOnly`, `BlueprintReadOnly` | The two locks. |
| `InsideHandleInteractionTag` | `in` | `EditDefaultsOnly`, `BlueprintReadOnly` | Component tag of the inside handle. |
| `OutsideHandleInteractionTag` | `out` | `EditDefaultsOnly`, `BlueprintReadOnly` | Component tag of the outside handle. |
| `DoorUnlockSuccessNotification` | 3 s, title `Door`, message `Door unlocked` | `EditAnywhere` | Shown when no lock remains engaged. |
| `DoorUnlockFailedNotification` | 3 s, title `Door`, message `Door locked` | `EditAnywhere` | Shown when a lock remains engaged. |

C++ code reads the locks through `GetInsideLock()` and `GetOutsideLock()`. `IsAnyHandleLocked()` is `BlueprintCallable` and returns `true` if either lock reports locked.

The default texts are built with `FText::FromString`, so they are not localizable. Override them if you localize your game.

## Lifecycle & Data Flow

### Initialization

1. The `ALimenLockDoor` constructor creates `InsideLock` and `OutsideLock`, and sets the default tags and notifications.
2. `ULimenLock::BeginPlay` sets the stored state to `bStartLocked && IsActive()`.
3. `ALimenLockDoor::BeginPlay` calls `Super::BeginPlay()`, which applies the door's start state.
4. It then walks `GetInteractableComponents()`. A component with the inside tag is bound to `InteractInsideHandle`. Otherwise, a component with the outside tag is bound to `InteractOutsideHandle`.

Binding happens once. Handle components added after `BeginPlay` are not picked up.

<!-- TODO: verify when ALimenInteractable populates GetInteractableComponents() and whether Blueprint-added components are included (LimenInteraction module) -->

### Lock operations

`IsLocked()` returns `false` if the component is inactive, and the stored flag otherwise.

`ChangeLockedState(Controller, Pawn, Test, bLock)` evaluates in this order:

| Step | Condition | Result |
| :--- | :--- | :--- |
| 1 | Stored state already equals `bLock` | Returns `true`. No keyword or activation check, no event. |
| 2 | Component inactive | Returns `false`. |
| 3 | `Test != Keyword` | Returns `false`. |
| 4 | Otherwise | Stores the state, broadcasts `OnLocked` or `OnUnlocked`, returns `true`. |

A `true` result therefore means "the lock is in the requested state", not "this keyword was accepted". Use `TryKeyword` to check the keyword itself. Step 1 compares the stored flag, not the result of `IsLocked()`.

A C++-only overload takes an array of keywords and tries them in order, returning `true` on the first success. An empty array returns `false`.

`SetLockedState` writes the flag directly. It skips the keyword and activation checks and broadcasts nothing.

`OnUnlocked` and `OnLocked` are native multicast delegates of type `FLimenLockEvent(AController*, APawn*)`. Blueprints cannot bind to them.

### Handle interaction

`ALimenLockDoor::Interact` is overridden to do nothing. Only the handles operate the door for players. When a handle is allowed to operate the door, it calls `ALimenDoorBase::Interact`, which toggles open and closed. That path opens with the default `bIgnoreRestrictions = true`, so only the handle rules below apply to it.

**Inside handle** (`InteractInsideHandle`):

1. If the inside lock is not locked, toggle the door.
2. If either lock is locked, *including when step 1 just ran*, try to unlock from inside and report the result.

**Outside handle** (`InteractOutsideHandle`):

1. If the outside lock is not locked, toggle the door and stop.
2. Otherwise, try to unlock from outside and report the result. The door does not move.

**Unlock attempt** from a given side:

1. Call `GetKeyFromPlayer` with that side's lock.
2. If the key is valid and matches that lock's keyword, call `ChangeLockedState` on that lock, requesting unlocked. The inside path checks `TryKeyword` explicitly, because its lock may already be unlocked.
3. If that returns `true`, call `SetLockedState(false)` on the opposite lock.
4. Call `OnDoorTryUnlock` with `bSuccess = !IsAnyHandleLocked()`.

An attempt that unlocks a locked handle does not move the door. The player interacts again to toggle.

### Outcome table

| Handle | Inside lock | Outside lock | Door toggles | Effect on locks |
| :--- | :--- | :--- | :--- | :--- |
| Inside | Unlocked | Unlocked | Yes | None. No attempt. |
| Inside | Unlocked | Locked | Yes | The inside keyword releases the outside lock. |
| Inside | Locked | Either | No | The inside keyword releases both. |
| Outside | Either | Unlocked | Yes | None. No attempt. |
| Outside | Either | Locked | No | The outside keyword releases both. |

When the inside lock is unlocked and the outside lock is locked, the key is compared with the **inside** keyword, not the outside one. The door toggles first and the unlock attempt follows. Without a matching key, the failure notification is therefore queued even though the door moved.

Releasing the opposite lock uses `SetLockedState`, so that lock does not broadcast `OnUnlocked`. In the case above, neither lock broadcasts, because the inside lock was already unlocked.

### Gating direct open requests

`ALimenLockDoor` overrides `OpenDoor` and `OpenDoorWithoutAnimation`. Both return early when `bIgnoreRestrictions` is `false` and `IsAnyHandleLocked()` is `true`, and otherwise call the base implementation.

* The refusal is silent. The state does not change, nothing is broadcast, and no notification is queued.
* Either lock blocks the request, whichever side the caller is on.
* The flag defaults to `true`. `OpenDoor()` with no arguments opens a locked door, and so does `BeginPlay` when `bStartOpen` is set.
* `CloseDoor` and `CloseDoorWithoutAnimation` are not gated.

### Releasing both locks from code

The protected, C++-only `UnlockAllLocks(Key, Controller, Pawn)` lets a subclass release the door outside a handle interaction:

1. An invalid key does nothing.
2. If the inside lock is locked and accepts the keyword, it is unlocked with `ChangeLockedState` and the outside lock is released with `SetLockedState(false)`.
3. Otherwise, if the outside lock is locked and accepts the keyword, the same happens with the sides swapped.
4. Otherwise nothing changes.

It does not move the door or call `OnDoorTryUnlock`. The module's handle interactions do not use it.

### Unlock notifications

The default `OnDoorTryUnlock` requires all of the following, and silently returns if any is missing:

1. The controller casts to `APlayerController`.
2. The player controller has a HUD.
3. The HUD has a `ULimenNotificationComponent`.

It then builds an `FLimenNotification` from the success or failure parameters and queues it on that component.

### Teardown

Neither class overrides a teardown function. The handle bindings are added with `AddUObject` and are not removed explicitly.

## Decoupling & Extension Points

| Extension point | Kind | Use it to |
| :--- | :--- | :--- |
| `GetKeyFromPlayer` | C++ `virtual`, returns `nullptr` by default | Return the key the player presents for a lock. Override it, or no handle interaction can unlock the door. |
| `OnDoorTryUnlock` | C++ `virtual` | Replace the notification with sound, animation, or UI. |
| `InteractInsideHandle`, `InteractOutsideHandle` | C++ `virtual` | Change the handle rules. |
| `UnlockAllLocks` | Protected C++ | Release both locks with one matching key. |
| `IsLocked`, `SetLockedState` | C++ `virtual`, `BlueprintCallable` | Add conditions in a lock subclass. |
| `InsideLock`, `OutsideLock` subobjects | `FObjectInitializer::SetDefaultSubobjectClass` | Use your own lock subclass on a door subclass. |
| `OnLocked`, `OnUnlocked` | Native delegates | React to keyword-validated transitions. |
| Handle tags | `FName` properties | Use your own component tags. |

`ChangeLockedState` is not virtual. It reads and writes the stored flag directly, so it does not go through `IsLocked` or `SetLockedState` overrides.

`ALimenLockDoor` is `Abstract`, and `GetKeyFromPlayer` is not a `UFUNCTION`, so a Blueprint cannot override it. A lock door that keys can open needs a C++ subclass.

## Limitations & Edge Cases

* **Code paths are not locked by default.** Pass `bIgnoreRestrictions = false` to make an open request respect the locks. Closing by direct call is never gated.
* **A locked handle also blocks closing.** If a lock is engaged while the door is open, that side's handle cannot close it.
* **`None` matches `None`.** A locked lock with no keyword accepts a key with no keyword.
* **Inactive at `BeginPlay` means unlocked.** Activating the lock later does not restore `bStartLocked`. Deactivating after `BeginPlay` keeps the stored flag, which applies again on reactivation.
* **State set before `BeginPlay` is lost.** `BeginPlay` overwrites `SetLockedState` with the start value.
* **Deactivated inside lock with a stored locked flag.** The inside handle operates the door, but `ChangeLockedState` returns `false` on the inactive component, so a key cannot release the outside lock from inside.
* **Keys are not consumed.** The module does not modify or destroy the key.
* **Key lookup arguments can be null.** Handle `nullptr` controller and pawn in `GetKeyFromPlayer`.
* **No replication or saving.** The module declares no replicated properties or RPCs, and marks no lock state for saving.

## Related

* [Quick Start: Locks and Keys](limen-doors-quickstart-locks-and-keys.md)
* [`ALimenLockDoor` API Reference](limen-doors-api-alimen-lock-door.md)
* [`ULimenLock` API Reference](limen-doors-api-ulimen-lock.md)
* [`ALimenKey` API Reference](limen-doors-api-alimen-key.md)
* [Door State](limen-doors-system-door-state.md)
* [Module Overview](limen-doors-overview.md)
