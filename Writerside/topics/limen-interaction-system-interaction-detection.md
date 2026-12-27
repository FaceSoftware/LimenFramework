# Interaction Detection

| |
:--- | :--- |
**Module** | `LimenInteraction` |
**Entry Point** | `ULimenInteractionComponent` (abstract `UActorComponent`) and its line-trace, proximity and physics subclasses |
**Dependencies** | `Core`, `LimenCore` (public); `CoreUObject`, `Engine`, `NetCore` (private) |

## Overview & Problem Solved

This system answers two questions for a pawn: *what can I interact with right now?* and *when does the interaction start and stop?* A detector component on the interaction owner picks at most one `ULimenInteractableComponent` per tick, sends hover notifications when that pick changes, and runs an interaction session against it on demand.

The detector does not know what the target does. All gameplay response lives on the target side (see [Interactables](limen-interaction-system-interactables.md)).

Choose a detector by how the target should be selected:

Detector | Selection rule | Typical use |
:--- | :--- | :--- |
`ULimenLineTraceInteractionComponent` | First active interactable returned by a sphere sweep along the view direction | First-person "look at and press" |
`ULimenProximityInteractionComponent` | Closest interactable within range of the owner | Third-person, top-down, no aiming |
`ULimenPhysicsInteractionComponent` | Blocking line trace along the view direction; grabs simulated bodies with a physics handle | Picking up and carrying physics props |

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`ULimenInteractionComponent`](limen-interaction-api-ulimen-interaction-component.md) | Base class. Owns the session state, the tick loop, replication, RPCs and the hover/interact delegates. |
[`ULimenLineTraceInteractionComponent`](limen-interaction-api-ulimen-line-trace-interaction-component.md) | Implements detection with `SweepMultiByChannel`. Its `UpdateInteraction` is `final`. |
[`ULimenProximityInteractionComponent`](limen-interaction-api-ulimen-proximity-interaction-component.md) | Creates a `USphereComponent` on the owner and tracks overlapping interactables. |
[`ULimenPhysicsInteractionComponent`](limen-interaction-api-ulimen-physics-interaction-component.md) | Creates a `UPhysicsHandleComponent` and holds the targeted body while the session is active. |
[`ULimenInteractableComponent`](limen-interaction-api-ulimen-interactable-component.md) | The target. A `UBoxComponent` that receives hover, start and stop calls. |
[`FRepInteractionParams`](limen-interaction-api-frep-interaction-params.md) | Replicated controller and pawn that are passed to the target callbacks. |
[`FRepInteractionUpdateData`](limen-interaction-api-frep-interaction-update-data.md) | Replicated target actor plus the component's `FGuid`. |

### Base settings

Property | Default | Notes |
:--- | :--- | :--- |
`InteractionRange` | `0` | Must be raised, otherwise nothing is detected. Negative authored values are clamped in `OnComponentCreated`. `SetInteractionRange` clamps negative and non-finite values to `0`. |
`bDebugMode` | `false` | Editor-only data. Draws the query shapes. |

The accessors `GetInteractionRange`, `SetInteractionRange`, `DebugMode`, `GetInteractionController`, `GetInteractionPawn` and `GetCurrentInteractableComponent` are public, exported members and can be called from other modules.

### Detector-specific settings

Class | Property | Default |
:--- | :--- | :--- |
Line trace | `InteractionCollisionChannel` (read with `GetTraceChannel()`) | `ECC_EngineTraceChannel1` |
Line trace | `LineTraceRadius` | `0` |
Proximity | `bScanInteractionFromViewEnd` | `false` |
Physics | `TraceChannel` | `ECC_Visibility` |
Physics | `HandleLinearStiffness` / `HandleLinearDamping` | `4000` / `200` |
Physics | `HandleAngularStiffness` / `HandleAngularDamping` | `1500` / `100` |
Physics | `InterpolationSpeed` | `50` |
Physics | `ThrowImpulseStrength` | `1200` (declared, but no code reads it; the component has no throw function) |

## Lifecycle & Data Flow

### Initialization

1. The constructor enables replication, auto-activation and ticking every frame. The component does not tick while the game is paused.
2. `BeginPlay` calls the virtual `SetupInteraction()` **only when the owner has authority**:
    * Line trace: adds the owner to the query's ignore list and disables complex tracing.
    * Proximity: if the owner has a root component, creates a query-only sphere attached to it with radius `InteractionRange` and profile `OverlapAllDynamic`, binds the overlap events, then iterates every other actor in the world once. Interactable components that are active, registered, query-enabled and within range are recorded.
    * Physics: creates and registers the physics handle with the stiffness, damping and interpolation values above, and adds the owner to the trace's ignore list.
3. Your game calls `SetupInteractionParams(Controller, Pawn)` on the authority, usually when the pawn is possessed. It does nothing on a non-authoritative owner. The values replicate to the owning client only.

### Runtime Execution

#### Per-tick detection

`TickComponent` runs on every machine that has the component:

1. Clears the current target and calls `UpdateInteraction(DeltaTime)`.
2. If a session is active and its target is invalid or no longer the current target, calls `StopInteraction()`. Looking or walking away therefore ends the session.
3. If the target changed:
    * writes the new actor and GUID to the update data and marks it dirty;
    * calls `NotifyUnHover` on the old target, then `NotifyHover` on the new one;
    * broadcasts `OnInteractableHover(Actor, Component)`, with null values when nothing is targeted.

Line-trace and proximity detectors take the view point from `GetOwnerViewPoint`: `GetActorEyesViewPoint` when the owner is a pawn, or `GetPlayerViewPoint` when it is a controller. They find nothing for any other owner type. The physics detector instead calls `GetActorEyesViewPoint` on its owner directly, whatever its type.

#### How each detector selects

* **Line trace:** sweeps a sphere of `LineTraceRadius` from the eyes to `InteractionRange` and takes the first hit that is an active interactable with a live owner. Overlap hits pass through, and the sweep ends at the first blocking hit, so geometry that blocks the chosen channel hides targets behind it.
* **Proximity:** the begin-overlap handler records any active interactable component that does not belong to the owner, and the end-overlap handler removes it. At query time `GetAllInteractablesInRange()` keeps only components that are active, registered, query-enabled, owned by a live actor other than the detector's owner, and whose **component location** is within `InteractionRange` of the owner's actor location. The closest one to the eyes, or to the end of the view ray when `bScanInteractionFromViewEnd` is set, becomes the target. No visibility or line-of-sight test is performed, even though the property comment mentions a "closest visible target". `GetAllInteractableActorsInRange()` returns the owners of the same filtered set.
* **Physics:** while a body is held (and the held component is active with a live owner), the held component stays targeted and the handle target follows the pawn's view at the original grab distance. Otherwise it runs `LineTraceSingleByChannel` and accepts only a **blocking** hit on an active interactable with a live owner.

#### Starting and stopping

`Interact()` uses `NETWORK_PREDICTION(InteractInternal(), Server_Interact())`, a macro from LimenCore.

<!-- TODO: verify NETWORK_PREDICTION semantics (LimenCore, Utils/LimenReplicationUtils.h). It is outside this module, so whether a client also runs the local call was not confirmed. -->

`InteractInternal` does the following:

1. Returns if a session is already active, or if there is no valid owner or world.
2. Runs detection again, so the target is the one detected at this moment. If nothing is detected, nothing happens.
3. If the target has `bUsedAsProxyInteractable` set, runs the [proxy flow](#proxy-targets).
4. Marks the session active, calls `Interact(Controller, Pawn)` on the target and logs `Interacted with: <Actor>` to `LogLimenInteraction`.
5. If the session is still active (the target's handlers did not call `StopInteraction()`), sends the reliable `Multicast_Interact`, which calls `Interacted(Component)`. The base implementation broadcasts `OnInteract`.

`StopInteraction()` follows the same pattern through `StopInteractInternal`. It does nothing without an active session. Otherwise it clears the session, calls `StopInteraction(Controller, Pawn)` on the target if it is still valid, and always sends `Multicast_StopInteract`, which calls `InteractionStopped(Component)`. `Component` is null there if the target was destroyed.

#### Proxy targets

A proxy target is replaced by a copy of its actor at the moment of interaction:

1. An actor of the same class is spawned with the original actor as its template. No location or rotation is passed to `SpawnActor`.
   <!-- TODO: verify where the template-spawned clone is placed; this is engine behaviour and is not set by the module. -->
2. `bUsedAsProxyInteractable` is cleared on **every** interactable component of the clone (the detector is a `friend` of `ULimenInteractableComponent`), so interacting with the clone later does not spawn another one.
3. The clone's component with the same name as the targeted one is selected. If there is none, the clone is destroyed and the interaction is aborted.
4. The original actor is hidden and its collision disabled. The session continues with the clone's component.

The detector never destroys the clone or restores the original. Native delegate bindings that other objects made on the original component are not copied to the clone; bindings the actor makes for itself during initialization (as `ALimenInteractable` does) are recreated.

#### Targeted overloads

`Interact(const AActor*)` and `Interact(ULimenInteractableComponent*)`:

* work only with authority and return `false` when a session is already active;
* reject null or inactive components and actors being destroyed;
* do **not** check range or line of sight, and do not apply the proxy flow;
* return `true` once the target's `Interact` has been called, and multicast the start only if the session is still active afterwards;
* stay active only while the detector also targets that component, otherwise the next tick stops the session. A body grabbed by the physics detector is reported as the current target, so it stays active.

The actor overload uses the first interactable component found on the actor.

#### Physics grab

`Interacted` grabs the component with the handle only when all of these hold: the component is valid, the handle exists, the target allows physics interaction, it is simulating physics, and both pawn and controller are set. In every other case it just broadcasts `OnInteract`. The grab records the component's transform relative to the pawn's eyes, excludes it from the trace, and grabs it at a point on the view axis at the original distance. The recorded rotation is never applied to the handle. No range or line-of-sight test applies while the body is held.

`InteractionStopped` resets the trace ignore list to the owner, clears the current target and the recorded grab data, and releases the body.

The handle only exists where `SetupInteraction` ran, so the grab itself happens on the authority. A client's `Interacted` only broadcasts `OnInteract`.

### Replication

Data | Condition | Client effect |
:--- | :--- | :--- |
`InteractionParams` | Owner only | Supplies controller and pawn to local target callbacks. |
`InteractionUpdateData` | Owner only, notify on change | `OnRep` resolves the component by GUID and broadcasts `OnInteractableHover`. |

The owning client also detects locally and broadcasts from its own tick. `OnRep` fires only when the received value differs from the client's local copy. It only broadcasts the delegate; it does not change the client's current target or call `NotifyHover` / `NotifyUnHover`.

### Teardown

`EndPlay` stops any active session (calling `StopInteractInternal` directly), sends `NotifyUnHover` to the previous target and resets the pointers. It does not broadcast a final `OnInteractableHover`. The proximity detector then destroys its sphere and empties its tracked sets. The physics detector releases and destroys its handle.

## Decoupling & Extension Points

* Subclass `ULimenInteractionComponent` and override the pure virtual `UpdateInteraction`, calling the protected `SetCurrentInteractable`, to add a new selection rule. `GetOwnerViewPoint` is available to subclasses.
* Override `SetupInteraction` for one-time authority setup.
* Override `Interacted` and `InteractionStopped` for effects that must run when the multicast arrives.
* Override `Interact` / `StopInteraction` to add gating rules.
* The proximity detector's `UpdateInteraction` and overlap handlers are virtual, so they can be refined. The line-trace `UpdateInteraction` is `final`.
* `RestartInteraction()` is `BlueprintCallable`. The base implementation is empty. The proximity detector calls `SetupInteraction()` again, without an authority check.
* Bind `OnInteractableHover` and `OnInteract`. Both are native C++ delegates with `(AActor*, ULimenInteractableComponent*)` and are not available to Blueprint.
* `ULimenInteractionComponent::IsInteractableActor(Actor)` is a static check for the presence of an interactable component.

## Limitations & Edge Cases

* **One session per detector.** Call `StopInteraction()` (for example on key release) before expecting another interaction.
* **Clients skip setup.** `SetupInteraction` is authority-only when triggered by `BeginPlay`. A client-side proximity detector has no sphere (calling `RestartInteraction()` on the client creates one), a client-side physics detector has no handle, and a client-side line trace does not ignore its owner, so owner collision that blocks the channel cuts the sweep short.
* **Remote pawns also tick.** Detectors run detection on every machine that has them, so hover callbacks can fire for other players' pawns, usually with a null controller. Filter local-only UI with `Controller && Controller->IsLocalController()`.
* **Networked targets.** `OnRep_InteractionUpdateData` asserts (`checkf`) if the client cannot find a component with the replicated GUID. Interactable actors and components need to be replicated.
  <!-- TODO: verify the ordering between a newly replicated component GUID and InteractionUpdateData on clients. -->
* **Destroyed targets.** No un-hover is sent to a destroyed component, and you should not rely on a final `OnInteractableHover(nullptr, nullptr)` in that case.
  <!-- TODO: verify TWeakObjectPtr comparison of a stale previous target against an empty current target. -->
* **Proximity radius** of the sphere is fixed when it is created. A smaller `InteractionRange` takes effect immediately through the distance filter, but a larger one needs `RestartInteraction()`.
* **Physics detector and default targets.** `ULimenInteractableComponent` forces the `OverlapAllDynamic` profile on initialization, and overlaps are not blocking hits. Set a blocking response on the trace channel at runtime, for example in `BeginPlay`.
* **Physics detector target switch.** When a session on a body that is not held ends because the view moved to another target, `InteractionStopped` clears the new target too. On the authority that tick reports no target, and the new one is hovered on the next tick.
* The base `.cpp` includes `Microsoft/AllowMicrosoftPlatformTypes.h` without the matching hide header.
  <!-- TODO: verify non-Windows builds of LimenInteractionComponent.cpp. -->

Automation tests for this system are registered under `Limen.Interaction.Detection` (`Private/Tests/LimenInteractionDetectionTests.cpp`).

## Related

* [Quick Start: Interaction Detection](limen-interaction-quickstart-interaction-detection.md)
* [Interactables](limen-interaction-system-interactables.md)
* [Module Overview](limen-interaction-module-overview.md)
