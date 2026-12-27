# Flashlight

| |
:--- | :--- |
**Module** | `LimenTools` |
**Entry Point** | `ALimenFlashlight` |
**Dependencies** | Public: `Core`, `CoreUObject`, `Engine`, `LimenInteraction`, `LimenAbilitySystem`. Private: `LimenCore` |

## Overview & Problem Solved

`ALimenFlashlight` is a ready-made [tool](limen-tools-system-tool-activation.md) that shows a spotlight while active. It also reports when actors that you register move into or out of its beam, with a line-of-sight test, so gameplay can react to being lit.

Use it when you need both the light and the "is this actor lit" notification. The detection is a point-in-cone test on registered actors; it is not an overlap query and does not find actors on its own.

## Architecture & Key Components

Type | Role |
:--- | :--- |
`ALimenFlashlight` | `ALimenTool` subclass. Switches the light and the detection with the tool state, and keeps the cone size in step with the light. |
`USpotLightComponent` (`Light`) | The visible beam. Becomes the root component if the actor has none yet, otherwise attaches to the root. |
[`ULimenConeTraceComponent`](limen-core-api-limen-cone-trace-component.md) (`ConeTrace`) | Tracks registered actors and broadcasts inside/outside transitions. |
[`FConeData`](limen-core-api-f-cone-data.md) | Cone description passed to `ConeTrace` every frame. |

### Members

Member | Access | Notes |
:--- | :--- | :--- |
`GetConeTraceComponent()` | Public, `BlueprintCallable` | Returns `ConeTrace`. |
`GetLight()` | Protected, `BlueprintCallable` | Returns `Light`. C++ code outside the class hierarchy cannot call it. |
`Light`, `ConeTrace` | Protected, `EditDefaultsOnly` | Each has a `BlueprintGetter`. |
`OnActorLitUpdate(AActor* Actor, const bool bIsInside)` | Protected, `BlueprintImplementableEvent` | Blueprint notification. It has no native implementation to override. |

## Lifecycle & Data Flow

1. **Initialization:** The constructor enables ticking, creates the spotlight (as root when no root exists), and creates the cone trace component.
2. **Begin play:** `ALimenTool::BeginPlay()` runs first and applies the initial state: `ToolActivated()` or `ToolDeactivated()`. A flashlight activated or restored before play stays on. The flashlight then binds `OnActorLitUpdate` to `ConeTrace->OnConeCollisionUpdate`.
3. **Runtime execution:**
   * `ToolActivated()` calls the parent, makes `Light` visible, and calls `ConeTrace->Activate(false)`.
   * `ToolDeactivated()` calls the parent, hides `Light`, and calls `ConeTrace->Deactivate()`. Neither visibility change propagates to child components.
   * `Tick()` builds cone data from the light's location and rotation, `OuterConeAngle * 2` as the full angle, and `AttenuationRadius` as the height, then passes it to `ConeTrace`. It does this whether or not the tool is active.
   * While active, `ConeTrace` checks each registered actor and broadcasts only when the result changes.
4. **Teardown:** `EndPlay()` calls the parent first. That deactivates an active flashlight, so lit actors receive `bIsInside == false` while `OnActorLitUpdate` is still bound. The flashlight then removes its binding.

```text
Tick: Light transform/angle/radius -> FConeData -> ConeTrace
ConeTrace tick (active only): registered actors -> distance, angle, line of sight
    -> OnConeCollisionUpdate -> OnActorLitUpdate (and your own bindings)
```

## Decoupling & Extension Points

* **`OnActorLitUpdate`:** Implement it in a Blueprint subclass of `ALimenFlashlight`.
* **`ConeTrace->OnConeCollisionUpdate`:** Bind from C++ or Blueprint without subclassing. This is the route for native code.
* **`ToolActivated()` / `ToolDeactivated()` / `CanActivate()`:** Override in a subclass to add sounds, effects, or a power requirement. Call `Super`.
* **Light settings:** Configure the spotlight in Blueprint defaults. Its outer cone angle and attenuation radius also set the detection angle and range.

## Limitations & Edge Cases

* **Nothing is detected by default.** The flashlight never calls `AddActorToCheck`. Your code must register each actor.
* **Detection follows the actor, not the light.** `ULimenConeTraceComponent` uses the flashlight actor's location and forward vector and ignores the apex and orientation in `FConeData`. If `Light` is offset or rotated relative to the actor, or you move only the light component, the visible beam and the detection area differ. Aim the actor.
* **Origin test only.** An actor counts as lit when its origin is in range, within the half angle, and visible to a line trace. Its bounds are not considered.
* **Trace channel.** `LineTraceCollisionChannel` defaults to channel value `0` and is `EditDefaultsOnly` on the component.
* **Holder occlusion.** The line trace ignores the flashlight and the tested actor only. Add a character that holds the flashlight with `AddLineTraceActorToIgnore`, after the flashlight has begun play.
* **Re-registering** an actor with `AddActorToCheck` resets it to "outside", so a lit actor reports `true` again.
* **Destroyed actors** are removed without an exit notification.
* **A custom root breaks the beam's attachment.** The spotlight is the native root. A subclass constructor that assigns a different `RootComponent` must attach `Light` to it.
* **Mobility is not set.** The constructor leaves the spotlight at the engine's default mobility. Set it to `Movable` for a flashlight that moves at runtime.
* **No battery and no replication.** The flashlight does not consume charge, and its state is not replicated.
* **Save and restore** follows [tool activation](limen-tools-system-tool-activation.md#save-and-restore): loading a record switches the light and the cone trace to the saved state. A saved "off" state applied before `BeginPlay` is lost when `bStartActive` is `true`.

See the [`ULimenConeTraceComponent`](limen-core-api-limen-cone-trace-component.md) page for its own behavior.

<!-- TODO: verify the ULimenConeTraceComponent behavior described on this page (actor-based detection, origin and line-of-sight test, trace defaults, notifications on deactivate, re-register, and destroy); its source is in LimenCore, outside this module -->

## Related

* [Quick Start: Flashlight](limen-tools-quickstart-flashlight.md)
* [Tool Activation](limen-tools-system-tool-activation.md)
* [Module Overview](limen-tools-overview.md)
