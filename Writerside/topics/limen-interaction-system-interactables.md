# Interactables

| |
:--- | :--- |
**Module** | `LimenInteraction` |
**Entry Point** | `ULimenInteractableComponent` (the detectable volume) and `ALimenInteractable` (actor base class) |
**Dependencies** | `Core`, `LimenCore` (`ALimenGameplayActor`), `LimenSaveSystem` (`ILimenSaveObjectInterface`) (public); `CoreUObject`, `Engine`, `NetCore` (private) |

## Overview & Problem Solved

This system is the target side of [Interaction Detection](limen-interaction-system-interaction-detection.md). Any actor becomes interactable by owning a `ULimenInteractableComponent`; no interface or base class is required. The component reports hover, start and stop events through delegates and replicates whether it is being used.

Use `ALimenInteractable` when you want virtual event hooks, "has been used" state and save-system identity on top of the raw component.

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`ULimenInteractableComponent`](limen-interaction-api-ulimen-interactable-component.md) | `UBoxComponent` detected by interaction components. Replicates interaction state and a per-component GUID. |
[`ULimenCinematicInteractableComponent`](limen-interaction-api-ulimen-cinematic-interactable-component.md) | Interactable with a camera and item socket, for player-controlled close-up sequences. |
[`ULimenInteractablePromptComponent`](limen-interaction-api-ulimen-interactable-prompt-component.md) | Stores a prompt text and broadcasts changes to UI. |
[`ALimenInteractable`](limen-interaction-api-alimen-interactable.md) | `ALimenGameplayActor` that binds its interactable components to virtual hooks and implements `ILimenSaveObjectInterface`. |
[`FInteractionParams`](limen-interaction-api-finteraction-params.md) | Replicated controller, pawn and active flag. |

### Component delegates

All four are native multicast delegates with the signature `(AController*, APawn*)`.

Delegate | Fired by |
:--- | :--- |
`OnHoverStart` | `NotifyHover`, when a detector starts targeting the component. |
`OnHoverEnd` | `NotifyUnHover`, when the detector's target changes or it ends play. |
`OnInteract` | `Interact`, on the authority and again on clients through replication. |
`OnInteractionStopped` | `StopInteraction`, the same way. |

### Component settings

Property | Default | Meaning |
:--- | :--- | :--- |
`bAllowPhysicsInteraction` | `false` | Lets the physics detector grab this body. Read with `AllowPhysicsInteraction()`. |
`bUsedAsProxyInteractable` | `false` | On interaction, a detector clones the owning actor and hides the original. Intended for actors in streamed levels that must survive level unload. The detector clears the flag on the clone's components, so the clone is not cloned again. Read with `UsedAsProxyInteractable()`. |

Both are `EditAnywhere, BlueprintReadWrite` protected properties.

## Lifecycle & Data Flow

### Initialization

1. The constructor enables overlap events, replication, auto-activation and component initialization, and disables ticking.
2. `Activate` records the collision responses and collision mode the first time it runs, if nothing has been recorded yet.
   <!-- TODO: verify whether engine auto-activation runs before InitializeComponent; if it does, the first recorded values are the authored ones, not OverlapAllDynamic. -->
3. `InitializeComponent` sets the collision profile to `OverlapAllDynamic` and, on the authority, generates `ReplicatedGuid`. **This overwrites any collision profile authored on the component.**
4. `ALimenInteractable::PostInitializeComponents` subscribes to every interactable component that exists at that moment. Components added later are not bound.

### Runtime Execution

1. A detector calls `NotifyHover`, `NotifyUnHover`, `Interact` or `StopInteraction`.
2. On the authority, `Interact` and `StopInteraction` store `{Controller, Pawn, bIsBeingInteracted}` and mark it dirty. The delegate is then broadcast.
3. Clients run `OnRep_IsBeingInteracted`, which calls the virtual `Interact` or `StopInteraction` again. Controllers only replicate to their owner, so other clients receive a null controller.
4. `ALimenInteractable` runs its virtual hook first and then broadcasts its own delegate of the same name.

`ALimenInteractable` hook | Base behaviour |
:--- | :--- |
`HoverStart` / `HoverEnd` | Empty. |
`Interact` | Sets `bWasInteracted` (saved) and the continuous-interaction flag. |
`InteractionStopped` | Clears the continuous-interaction flag. |

Query the state with `HasBeenInteracted()` and `IsBeingContinuouslyInteracted()` on the actor, or `IsBeingInteracted()` on the component. Only the component flag is replicated; the actor flags are updated on each machine by its local hooks.

`ALimenInteractable::GetInteractableComponents()` returns every interactable component. The template form, `GetInteractableComponents<T>()`, returns only the components that are a `T` and contains no null entries.

### Activation

* `Deactivate` returns immediately if the component is not active. Otherwise it records collision responses, collision mode and physics simulation, stops simulating and disables all collision.
* `Activate` restores the recorded values and resumes simulation if `Deactivate` had stopped it.

A deactivated interactable is invisible to every detector, and an active session on it ends on the detector's next tick.

`Activate` does not check whether the component is already active. Calling it on an active component re-applies the last recorded collision values and discards collision changes made since then.

<!-- BUG: ULimenInteractableComponent::Activate re-applies the cached collision snapshot even when already active, reverting later runtime collision changes. -->

### Prompts

`ULimenInteractablePromptComponent` exposes `GetPromptText()`, `SetPromptText()` and the Blueprint-assignable `OnPromptChanged`. `SetPromptText` broadcasts on every call, even if the text is unchanged. It is not replicated, and nothing in the module connects it to a detector: your UI reads it from the hovered actor.

### Saving

Member | Behaviour |
:--- | :--- |
`ShouldSaveData` / `ShouldLoadData` | Return `true`. |
`GetUniqueDeterministicId` | Returns `UniqueName` unchanged. |
`SetUniqueName` | Sets `UniqueName` (also editable per instance). |
`PreDataSaved`, `PostDataSaved`, `PreDataLoaded`, `PostDataLoaded` | Empty overrides. |

`bWasInteracted` is marked `SaveGame`. The module does not react to it being loaded; override `PostDataLoaded` to restore visuals from `HasBeenInteracted()`.

`UniqueName` defaults to `NAME_None`, so unnamed interactables all report the same identifier.

<!-- TODO: verify how LimenSaveSystem handles NAME_None or duplicate identifiers (including a proxy clone, which is template-spawned from the original). -->

### Cinematic interaction

`ULimenCinematicInteractableComponent` adds a `CinematicCamera` and an `ItemSocket`. `TransitionParameters` defaults to a 3-second ease-in view blend.

1. Assign the actor to show with `AddItem(ALimenGameplayActor*)`. It is attached and teleported to the socket; both operations are wrapped in `verify`. A null argument is ignored.
2. Every `Interact` call stores the controller (cast to `APlayerController`) and the pawn.
3. `Interact` with a non-player controller (AI or null) behaves like the base component, then also broadcasts `OnCinematicTriggered` with a null player controller.
4. `Interact` with an `APlayerController` **only** broadcasts `OnCinematicTriggered`. The base `OnInteract` is deferred and `IsBeingInteracted()` stays `false`. The detector still treats the session as started, so releasing it produces `OnInteractionStopped` even if `NotifyInteract` was never called.
5. Your handler calls `StartCinematic(PlayerController, Pawn)`. It asserts that both arguments and the item are set, stores the arguments (a preceding `Interact` call is not required), records the current view target, then runs `OnCinematicStarted` and broadcasts `OnCinematicStart`. The base hook activates the camera, disables pawn input, flushes pressed keys, blends the view to the owner actor and calls `AddToGameplay()` on the item.
6. Call `NotifyInteract()` when the deferred interaction should happen. This runs the base `Interact`. It asserts if no player controller is stored.
7. Call `StopCinematic()`. It blends back to the recorded view target. If the blend time is zero or negative the cleanup runs immediately; otherwise it runs on a timer after the blend time.

The cleanup, in order:

* runs `OnCinematicStopped`, whose base implementation deactivates the camera, re-enables the pawn's input if the pawn is still valid, and calls `RemoveFromGameplay()` on the item if it is still valid;
* broadcasts `OnCinematicEnd` (arguments may be null if those objects were destroyed);
* clears the player, pawn, view target and item references.

Because the item reference is cleared, call `AddItem` again before the next `StartCinematic`. The references are cleared *after* `OnCinematicEnd`, so do not call `AddItem` or `StartCinematic` directly from that handler.

Other members:

* `SetItemRelativeTransform` moves the socket.
* `AttachSubComponents` sets up attachment for construction-time use; the module never calls it. `OnComponentCreated` attaches both sub-components and disables camera auto-activation.
* In the editor, changing `CinematicCameraOffset` or `ItemSocketTransform` applies the value to the sub-component. Nothing else applies `CinematicCameraOffset`.
  <!-- TODO: verify the property-name check in PostEditChangeProperty also matches when a nested field of the transform is edited. -->
* `GetCurrentPlayerController`, `GetCurrentPawn` and `GetItemActor` are protected accessors.

### Teardown

* `ULimenInteractableComponent` and `ALimenInteractable` have no `EndPlay` logic of their own. If a target component is destroyed during a session, the detector ends the session on its next tick without calling `StopInteraction` on the destroyed component.
* `ULimenCinematicInteractableComponent::EndPlay` completes a **pending** shutdown (after `StopCinematic`, before the blend timer fired) immediately, including `OnCinematicEnd`. The timer is also bound weakly to the component, so it cannot call into a destroyed object.

## Decoupling & Extension Points

* Bind the component delegates to make any actor interactable without subclassing.
* Subclass `ALimenInteractable` and override the four hooks. Call `Super` from `Interact` and `InteractionStopped` to keep the state flags correct.
* Override the component's `Interact`, `StopInteraction`, `NotifyHover`, `NotifyUnHover`, `Activate`, `Deactivate`, `AllowPhysicsInteraction` or `IsBeingInteracted`.
* Override the cinematic component's `StartCinematic` / `StopCinematic`, or `OnCinematicStarted` / `OnCinematicStopped` to change the presentation. Call `Super` unless you replace all of it.

## Limitations & Edge Cases

* **One user per component.** There is a single replicated controller/pawn/flag. A second detector interacting with the same component overwrites it, and the first stop clears the flag. Hover notifications are likewise per detector: one `OnHoverEnd` does not mean nobody is hovering.
* **Activation is local.** The collision changes made by `Activate` / `Deactivate` happen only on the machine that calls them; this module replicates none of them.
* **Late or newly relevant clients** can receive `OnInteractionStopped` without a preceding `OnInteract`, because the replicated state after a stop still differs from the default.
* Interaction state replicates on change, so a very short start/stop pair can be coalesced and never reach clients.
* The component needs its owning actor to replicate for clients to receive state and resolve the GUID.

Cinematic component:

* `StartCinematic` does not cancel a pending stop timer. If it is called during the blend-out, the old timer later tears down the new cinematic. Calling it while a cinematic is running also replaces the recorded view target with the current one, so the original view is lost.
  <!-- BUG: ULimenCinematicInteractableComponent::StartCinematic has no restart guard: it keeps a pending stop timer armed and overwrites PlayerOriginalViewTarget. -->
* `Interact` overwrites the stored player and pawn even while a cinematic is running. An AI (or second player) interacting then changes whom `StopCinematic` and the cleanup act on; with a non-player controller, `StopCinematic` dereferences a null pointer.
  <!-- BUG: ULimenCinematicInteractableComponent::Interact overwrites PlayerController/PlayerPawn of a running cinematic. -->
* `StopCinematic` dereferences the stored player controller without checking it. Call it only while a cinematic is running and the controller exists.
  <!-- BUG: ULimenCinematicInteractableComponent::StopCinematic dereferences PlayerController without a validity check. -->
* `EndPlay` does not tear down a cinematic that is still running (no `StopCinematic` call): pawn input stays disabled and the item stays in gameplay.
* In multiplayer the cinematic component has no RPCs. On the owning client, replicated state calls the overridden `Interact`, which broadcasts `OnCinematicTriggered` there instead of `OnInteract`.

## Related

* [Quick Start: Interactables](limen-interaction-quickstart-interactables.md)
* [Items and Item Actions](limen-interaction-system-items.md)
* [Module Overview](limen-interaction-module-overview.md)
