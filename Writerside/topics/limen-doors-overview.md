# LimenDoors

| | |
| :--- | :--- |
| **Plugin** | `LimenInteraction` |
| **Module Type** | `Runtime` |
| **Loading Phase** | `Default` |
| **Public Dependencies** | `Core`, `LimenCore`, `LimenInteraction` |
| **Private Dependencies** | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `LimenCore`, `LimenNotifications`, `LimenSaveSystem` |
| **Plugin Dependencies** | `LimenCore`, `Niagara` (declared by `LimenInteraction.uplugin`) |

## Overview

`LimenDoors` provides interactable doors for LimenFramework. It contains two systems:

* **Door State** — an abstract door actor that tracks whether it is open, closed, or in transition. The visuals are supplied by a subclass.
* **Locks and Keys** — a keyword-based lock component, a key item, and a door with independent inside and outside locks and handles.

The door base class knows nothing about locks. Locking is layered on top by `ALimenLockDoor`, which gates *handle interactions*. It also refuses `OpenDoor` and `OpenDoorWithoutAnimation` when `bIgnoreRestrictions` is `false` and either lock is engaged. The flag defaults to `true`, and closing by direct call is never gated.

`FLimenDoorsModule` is the module entry point. Its `StartupModule` and `ShutdownModule` implementations are empty, so including the module has no startup side effects.

## Systems

| System | Entry Point | Architecture | Quick Start |
| :--- | :--- | :--- | :--- |
| Door State | `ALimenDoorBase` | [Door State](limen-doors-system-door-state.md) | [Set up a door](limen-doors-quickstart-door-state.md) |
| Locks and Keys | `ALimenLockDoor`, `ULimenLock` | [Locks and Keys](limen-doors-system-locks-and-keys.md) | [Set up a locked door](limen-doors-quickstart-locks-and-keys.md) |

## Public Types

| Type | Kind | Header | Purpose |
| :--- | :--- | :--- | :--- |
| [`ALimenDoorBase`](limen-doors-api-alimen-door-base.md) | Abstract actor, derives from `ALimenInteractable` | `Doors/LimenDoorBase.h` | Door state machine and animation hooks. |
| [`ELimenDoorState`](limen-doors-api-e-limen-door-state.md) | Enum | `Doors/LimenDoorBase.h` | Settled and transitional door states. |
| [`ALimenLockDoor`](limen-doors-api-alimen-lock-door.md) | Abstract actor, derives from `ALimenDoorBase` | `Doors/LimenLockDoor.h` | Door with inside and outside locks and handles. |
| [`ULimenLock`](limen-doors-api-ulimen-lock.md) | Actor component | `Components/LimenLock.h` | Keyword-checked lock state. |
| [`ALimenKey`](limen-doors-api-alimen-key.md) | Actor, derives from `ALimenItemBase` | `Keys/LimenKey.h` | Item that carries a lock keyword. |
| [`FLimenDoorsModule`](limen-doors-api-flimen-doors-module.md) | Module interface | `LimenDoors.h` | Module entry point. |

## Automation Tests

The module ships development automation tests under `Private/Tests/`, compiled when `WITH_DEV_AUTOMATION_TESTS` is set:

| Test | Covers |
| :--- | :--- |
| `Limen.Interaction.Doors.WorldTransitions` | Start state, state transitions, and state-change event counts. |
| `Limen.Interaction.Doors.LockKeywordsAndEvents` | Keyword validation, lock events, and inactive locks. |
| `Limen.Interaction.Doors.MissingWrongAndMatchingKeys` | Handle interactions with missing, wrong, and matching keys. |
| `Limen.Interaction.Doors.InsideKeyWithUnlockedInsideLock` | Releasing the outside lock from an unlocked inside handle requires the inside keyword. |
| `Limen.Interaction.Doors.UnlockAllLocks` | `UnlockAllLocks` with null, wrong, and matching keys. |
| `Limen.Interaction.Doors.SynchronousCompletionAndReversal` | Listeners and animation events that finish or reverse a transition immediately. |
| `Limen.Interaction.Doors.InstantTransitionNavigation` | Navigation relevance for start states and instant transitions. |

The tests call the handle functions directly. They do not cover the binding of handle interaction components in `BeginPlay`, the `bIgnoreRestrictions = false` path, or the built-in notifications (the test door replaces `OnDoorTryUnlock`).
