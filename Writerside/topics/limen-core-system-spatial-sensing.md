# Spatial Sensing

 | |
 :--- | :--- |
 **Module** | `LimenCore` |
 **Entry Point** | `ULimenConeTraceComponent`, `ULimenFastScreenVisibilityChecker` |
 **Dependencies** | `LimenCore`, `Engine` |

## Overview & Problem Solved

Two actor components that watch a list of actors you register and report when their state changes:

* `ULimenConeTraceComponent` answers "is this actor in front of my owner, in range and not occluded?" Use it for simple vision cones. For stimulus memory, multiple senses or team filtering, use the engine's AI Perception instead.
* `ULimenFastScreenVisibilityChecker` answers "is this actor on a player's screen?" using a bounds-versus-frustum test followed by optional line traces. Use it for gameplay that depends on what a player can see.

Neither component searches the world. Only registered actors are evaluated.

## Architecture & Key Components

The two components are independent of each other. Each owns its tracked-actor map and reports changes through its own delegate.

 Type | Role |
 :--- | :--- |
 `ULimenConeTraceComponent` | Cone membership and occlusion test relative to the owner actor. |
 `FConeData` | Cone description from `Namespaces/LimenCoreMath.h`. Header-only; build it with `FConeData::FromAngle`. |
 `FActorConeUpdate` | Dynamic multicast delegate `(AActor* Actor, const bool bIsInside)`, Blueprint assignable. |
 `ULimenFastScreenVisibilityChecker` | On-screen test from a player controller's cached camera view. |
 `FVisibilityUpdate` | Nested native multicast delegate `(AActor* Actor, bool bIsVisible)`, C++ only. |

## Lifecycle & Data Flow

1. **Initialization:**
   * Cone trace: ticks every 0.015625 s, has an invalid default cone and traces on collision channel `0` (`ECC_WorldStatic`). `BeginPlay` resets the ignore list to a placeholder slot plus the owner. The component does nothing until it is active.
   * Visibility checker: ticks every frame. Defaults are `CollisionChannel = ECC_Visibility`, `TraceResolution = 0.05`, `MaxTracesPerAxis = 16` and `MaxViewDistance = 0` (unlimited). It needs `SetPlayerController` before it can evaluate anything.
2. **Runtime Execution:**
   * Cone trace, each tick while active and with a valid cone, for each registered actor:
     1. Reject if the distance between owner and actor locations exceeds the cone height.
     2. Reject if the angle between the owner's forward vector and the direction to the actor is at least half the cone angle.
     3. Line trace from the owner location to the actor location, ignoring the tested actor, the owner and extra ignored actors. Any blocking hit means "outside".
     4. Broadcast only if the inside state changed.
   * Visibility checker, each tick with a resolvable camera view, for each tracked actor:
     1. Take `GetComponentsBoundingBox()`. If it is invalid, keep the previous state.
     2. Not visible if `MaxViewDistance` is set and the box is farther than that.
     3. Not visible if the box lies fully outside one of five frustum planes (forward, left, right, top, bottom).
     4. If `TraceResolution` is zero or less, visible.
     5. Otherwise project the eight box corners, clamp the screen rectangle to the frustum and cast a grid of rays. Each axis has `ceil(projected size in cm * TraceResolution)` samples, clamped from 1 to `MaxTracesPerAxis`. The actor is visible if at least one ray's first blocking hit is that actor. Traces are complex and ignore the component's owner and the player's pawn.
     6. Changes are collected and broadcast after the whole loop.
3. **Teardown:**
   * Cone trace: `Deactivate` sets every "inside" actor to outside and broadcasts it.
   * Visibility checker: when deactivating an active component, `Deactivate` marks **every** tracked actor invisible and broadcasts `false` for each, including actors that were already invisible.
   * Destroying either component does not itself send these notifications. <!-- TODO: verify the engine does not call Deactivate during component destruction. -->

## Decoupling & Extension Points

* Both report through delegates, so tracked actors need no interface or component.
* Cone trace: `LineTraceCollisionChannel` is `EditDefaultsOnly`. `AddLineTraceActorToIgnore` (C++ only) excludes extra actors from occlusion traces.
* Visibility checker: `CollisionChannel`, `TraceResolution`, `MaxTracesPerAxis` and `MaxViewDistance` are protected, editable and Blueprint writable. `ShouldActivate` is a protected virtual.
* `bDebugTrace` draws rays and bounds; `bDebugVisibility` logs changes. Both exist only in editor builds.

## Limitations & Edge Cases

**Cone trace**

* It does not auto-activate. Without `Activate` or Auto Activate, nothing is evaluated.
* `Activate(bool bReset)` is redeclared without a default argument, so C++ code must pass a value. It does not reset tracked state.
* Only the height and angle of `FConeData` are used. Its apex and orientation are ignored in favor of the owner's location and forward vector; they only need to be valid.
* "Height" is used as a spherical range, not as distance along the cone axis.
* Only actor locations are tested, not bounds. An actor at exactly the owner's location counts as outside.
* There is no way to stop tracking an actor. Destroyed actors are not reported as leaving.
* Calling `AddActorToCheck` for an actor already tracked resets its state, so "inside" is broadcast again.
* Events fire while the component iterates its map. Do not call `AddActorToCheck` from a handler.
* `AddLineTraceActorToIgnore` calls made before `BeginPlay` are discarded. There is no removal function. `AddLineTraceActorToIgnore` and `SetConeData` are not Blueprint callable.

**Visibility checker**

* `IsVisible` returns the cached result of the last tick. It does not test on demand.
* `IsVisible` on an untracked actor hits `ensureAlways` and then `checkNoEntry()`, which halts builds with checks enabled.
* Only the `SetPlayerController` camera manager is used. The header comment about the pawn's camera component does not match the implementation.
* Actors without colliding components have invalid bounds and are never updated.
* With traces enabled, the actor must block `CollisionChannel`. Many pawn capsule profiles ignore Visibility. A hit on a separate attached actor counts as occlusion.
* In editor builds every sample ray is cast. Other builds stop at the first hit, so profile outside the editor.
* Destroyed actors stay in the map without a notification. During `Deactivate` they are broadcast as `nullptr`.
* `Deactivate` broadcasts while iterating the map, so do not start or stop tracking from those callbacks.
* Auto-activation can be rejected before `BeginPlay` because `ShouldActivate` requires `HasBegunPlay()`. The component may still tick while reporting inactive, and `Deactivate` then has no effect. Call `Activate()` after `BeginPlay`. <!-- TODO: verify this engine activation/tick interaction for components created as default subobjects. -->
* The frustum uses the cached view's FOV and aspect ratio, which may differ from the real viewport. <!-- TODO: verify the AspectRatio_MaintainYFOV branch; it treats FOV as vertical, which may overestimate the frustum. -->

**Both** run on the game thread and do not replicate.

## Related

* [Quick Start: Spatial Sensing](limen-core-quickstart-spatial-sensing.md)
* [Module Overview](limen-core-module-overview.md)
