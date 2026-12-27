# Door State

| | |
| :--- | :--- |
| **Module** | `LimenDoors` |
| **Entry Point** | `ALimenDoorBase` |
| **Dependencies** | `LimenInteraction` (`ALimenInteractable` base class), `Engine` |

## Overview & Problem Solved

A door is rarely just "open" or "closed". It spends time animating, can be asked to reverse halfway, and sometimes must be placed already open. `ALimenDoorBase` keeps this state in one place and separates it from the visuals:

* C++ decides **whether** a transition starts and records the current state.
* A subclass (normally a Blueprint) decides **how** the door moves.
* The subclass reports back when the movement ends.

Use it for any door that has a binary open/closed result. If the door also needs keys and handles, use `ALimenLockDoor`, described in [Locks and Keys](limen-doors-system-locks-and-keys.md).

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ALimenDoorBase`](limen-doors-api-alimen-door-base.md) | Abstract, Blueprintable actor derived from `ALimenInteractable`. Owns the state, transition functions, animation hooks, and change delegate. |
| [`ELimenDoorState`](limen-doors-api-e-limen-door-state.md) | Blueprint-visible enum that describes the current state. |
| `OnDoorStateChanged` | Native multicast delegate `FOpenStateChangedDelegate(ELimenDoorState)`. |
| `DoorComponentTag` | `FName` that selects the primitive component whose navigation relevance follows the door. |

### States

| State | Meaning | Set by the module when |
| :--- | :--- | :--- |
| `Undefined` (hidden) | No open or closed state has been applied yet. | Construction. |
| `Open` | Fully open. | `OpenDoorWithoutAnimation`, or `NotifyAnimationFinished(true)`. |
| `Closed` | Fully closed. | `CloseDoorWithoutAnimation`, or `NotifyAnimationFinished(false)`. |
| `Opening` | Open animation in progress. | `OpenDoor`. |
| `Closing` | Close animation in progress. | `CloseDoor`. |
| `OpenFailed` | Intended for an "open failed" animation. | Never. Only a subclass can assign it through `SetDoorState`. |
| `CloseFailed` | Intended for a "close failed" animation. | Never. Only a subclass can assign it through `SetDoorState`. |
| `MAX` (hidden) | Enumerator limit. | Never. |

### Configuration

| Property | Type | Default | Editable | Effect |
| :--- | :--- | :--- | :--- | :--- |
| `bStartOpen` | `bool` | `false` | `EditAnywhere` (defaults and instances) | Selects the state applied in `BeginPlay`. |
| `DoorComponentTag` | `FName` | `None` | `EditDefaultsOnly` | Tag of the primitive whose navigation relevance is updated when the door settles open or closed. |

## Lifecycle & Data Flow

### Initialization

1. The constructor sets `bStartOpen = false` and the state to `Undefined`.
2. `BeginPlay` calls `Super::BeginPlay()` first. This includes the Blueprint **Event BeginPlay**, so the door state is still `Undefined` there unless something has already changed it.
3. It then calls `OpenDoorWithoutAnimation()` if `bStartOpen` is true, otherwise `CloseDoorWithoutAnimation()`.
4. That call runs the matching Blueprint pose event, stores the state, updates navigation relevance, and broadcasts `OnDoorStateChanged`.

`SetStartOpen` only changes the stored flag. Calling it after `BeginPlay` does not move the door. For a runtime-spawned door, use deferred spawning and call it before finishing the spawn.

### Runtime execution

A request enters the system in one of three ways:

* **Direct calls** — `OpenDoor`, `CloseDoor`, and their `WithoutAnimation` variants (all `BlueprintCallable`).
* **Interaction** — the protected `Interact(AController*, APawn*)` override.
* **Subclass toggle** — the protected, C++-only `ToggleOpenState()`.

#### Transition rules

| Function | Ignored when state is | Blueprint event | Resulting state |
| :--- | :--- | :--- | :--- |
| `OpenDoor` | `Open`, `Opening` | `DoorOpenAnimation` | `Opening` |
| `CloseDoor` | `Closed`, `Closing` | `DoorCloseAnimation` | `Closing` |
| `OpenDoorWithoutAnimation` | `Open` | `SetDoorOpenWithoutAnimation` | `Open` |
| `CloseDoorWithoutAnimation` | `Closed` | `SetDoorCloseWithoutAnimation` | `Closed` |

Every call that is not ignored broadcasts `OnDoorStateChanged` with the new state. The order of the steps differs between the two kinds of transition.

**Animated** (`OpenDoor`, `CloseDoor`):

1. Store `Opening` or `Closing`.
2. Broadcast `OnDoorStateChanged`.
3. Run the animation event, but only if the state is still the one stored in step 1. A listener that finished or reversed the transition during the broadcast therefore suppresses the outdated animation.

**Instant** (`OpenDoorWithoutAnimation`, `CloseDoorWithoutAnimation`):

1. Run the pose event. The door still reports its previous state inside this event.
2. Store `Open` or `Closed`.
3. Update navigation relevance.
4. Broadcast `OnDoorStateChanged`.

The instant variants are only ignored when the door is already in the target state, so they also interrupt a transition that is in progress.

`Interact` and `ToggleOpenState` choose the opposite direction:

| Current state | Action |
| :--- | :--- |
| `Open`, `Opening` | Close |
| `Closed`, `Closing` | Open |
| `Undefined`, `OpenFailed`, `CloseFailed` | Nothing |

`Interact` forwards the controller and pawn to `OpenDoor` or `CloseDoor`. `ToggleOpenState` passes `nullptr` for both. Neither passes `bIgnoreRestrictions`, so it keeps its default of `true`. The base implementations of the four transition functions do not use the controller, pawn, or flag.

<!-- TODO: verify how ALimenInteractable (LimenInteraction module) routes a player interaction to Interact -->

#### Finishing an animation

`NotifyAnimationFinished(bool bIsOpenAnimation)` is protected and `BlueprintCallable`. The subclass must call it when the movement ends, or the door stays in `Opening` or `Closing`. It performs these steps:

1. Sets the state to `Open` or `Closed` according to the argument. It does not check the current state.
2. Updates navigation relevance.
3. Broadcasts `OnDoorStateChanged`, even if the state did not change.

It is safe to call this synchronously, from inside `DoorOpenAnimation`, `DoorCloseAnimation`, or a state listener. The transitional state is stored before either of them runs, so listeners receive the transitional state followed by the settled one.

#### Reversing mid-animation

`OpenDoor` is accepted while `Closing`, and `CloseDoor` while `Opening`. The module does not cancel the interrupted animation. If that animation still reports completion, it commits the wrong state. The subclass must make sure only the latest movement calls `NotifyAnimationFinished`.

A listener may also reverse the door from inside the broadcast. The nested request broadcasts the new state immediately, and the outer broadcast then continues. Other listeners can therefore receive the older state after the newer one. Read `GetDoorState()` in a handler when the current state matters.

#### Navigation updates

`OpenDoorWithoutAnimation`, `CloseDoorWithoutAnimation` (and therefore `BeginPlay`), and `NotifyAnimationFinished` share one private helper:

1. It collects the `UPrimitiveComponent`s tagged with `DoorComponentTag`.
2. It asserts with `check` that there is at most one.
3. If one exists, it calls `SetCanEverAffectNavigation` with `true` for an open door and `false` for a closed door.

`Opening`, `Closing`, and `SetDoorState` do not change the setting. During a transition the component keeps the value of the last settled state.

### Teardown

The class overrides no teardown function. It creates no timers, handles, or external bindings of its own. Cleanup of anything a subclass starts, such as timelines or timers, belongs to that subclass.

## Decoupling & Extension Points

| Extension point | Kind | Use it to |
| :--- | :--- | :--- |
| `DoorOpenAnimation` | `BlueprintImplementableEvent` | Play the opening movement. |
| `DoorCloseAnimation` | `BlueprintImplementableEvent` | Play the closing movement. |
| `SetDoorOpenWithoutAnimation` | `BlueprintImplementableEvent`, `BlueprintCallable` | Apply the open pose immediately. |
| `SetDoorCloseWithoutAnimation` | `BlueprintImplementableEvent`, `BlueprintCallable` | Apply the closed pose immediately. |
| `OpenDoor`, `CloseDoor`, and `WithoutAnimation` variants | C++ `virtual` | Add conditions, or drive movement from C++. |
| `bIgnoreRestrictions` | Parameter of both open functions | Let a subclass enforce restrictions when the caller passes `false`, as `ALimenLockDoor` does. |
| `Interact` | C++ `virtual` | Change what a generic interaction does. |
| `SetDoorState` | Protected C++ | Assign a state silently, without a broadcast. |
| `OnDoorStateChanged` | Native delegate | React to state changes from other code. |

The four events are Blueprint-only hooks. A C++ subclass cannot implement them with `_Implementation` functions. Override the virtual transition functions instead, as shown in the [Quick Start](limen-doors-quickstart-door-state.md).

The two pose events apply visuals only. Calling them directly does not change the door state.

## Limitations & Edge Cases

* **The base class imposes no restrictions.** `ALimenDoorBase` never reads `bIgnoreRestrictions`. The flag only matters in a subclass that checks it.
* **Listener order is not protected.** A listener that reverses the door during a broadcast can make later listeners see outdated states.
* **No replication.** `DoorState` is a plain private member and the module declares no replicated properties or RPCs.
* **No persistence.** Nothing in this module's source marks door state for saving, although `LimenSaveSystem` is a declared dependency.
* **Delegate is C++ only.** `OnDoorStateChanged` is not a dynamic delegate, so Blueprints cannot bind to it.
* **State query is split.** `IsOpen()` is `BlueprintCallable` and true only for `Open`. `GetDoorState()` is C++ only.
* **Late listeners miss the start state.** Bind first, then read `GetDoorState()` to synchronize.
* **Calls before `BeginPlay` are not durable.** `BeginPlay` applies the `bStartOpen` state afterwards and can override them.
* **One tagged primitive.** Two or more primitives with `DoorComponentTag` trigger an assertion when the door settles, including the start state applied in `BeginPlay`.

## Related

* [Quick Start: Door State](limen-doors-quickstart-door-state.md)
* [`ALimenDoorBase` API Reference](limen-doors-api-alimen-door-base.md)
* [`ELimenDoorState` API Reference](limen-doors-api-e-limen-door-state.md)
* [Locks and Keys](limen-doors-system-locks-and-keys.md)
* [Module Overview](limen-doors-overview.md)
