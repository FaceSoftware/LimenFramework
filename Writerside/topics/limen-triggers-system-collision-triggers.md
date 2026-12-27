# Collision Triggers

 | |
 :--- | :--- |
 **Module** | `LimenTriggers` |
 **Entry Point** | `ALimenTrigger` (abstract actor; subclass it) |
 **Dependencies** | `Core`, `CoreUObject`, `Engine`, `LimenCore` |

## Overview & Problem Solved

Level logic often has to react when something enters, leaves, or bumps into a region. Without a shared base, each actor creates its own collision component, binds three delegates, and has to remember to unbind them. `ALimenTrigger` does that once: a subclass overrides only the events it cares about.

Use it when you want an actor whose main job is to react to a box volume, and you want the [`ALimenGameplayActor`](limen-core-api-limen-gameplay-actor.md) ability to remove it from gameplay and restore it later. If you only need overlap events on an actor that already has its own collision components, bind to those components directly.

The base class does not filter actors, limit how often it fires, or expose delegates of its own. Add those in your subclass.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ALimenTrigger`](limen-triggers-api-a-limen-trigger.md) | Abstract actor. Creates the box, binds and unbinds its delegates, and declares the three virtual handlers. |
 `UBoxComponent` (subobject `TriggerArea`) | The root component and the trigger volume. Returned by `GetCollisionComponent()`. |
 [`ALimenGameplayActor`](limen-core-api-limen-gameplay-actor.md) | Parent class from `LimenCore`. Provides replication and the gameplay state used to disable and restore the trigger. |

<!-- TODO: verify ALimenGameplayActor's replication and RemoveFromGameplay()/AddToGameplay() behavior (LimenCore source, outside this module) -->

```text
UBoxComponent "TriggerArea" (root)
    │ OnComponentBeginOverlap ──► ComponentBeginOverlap (virtual)
    │ OnComponentEndOverlap   ──► ComponentEndOverlap   (virtual)
    │ OnComponentHit          ──► ComponentHit          (virtual)
    ▼
Your ALimenTrigger subclass
```

### Class Declaration

`ALimenTrigger` is declared `UCLASS(Abstract, NotBlueprintable)`:

* It cannot be placed or spawned itself.
* A Blueprint class cannot derive from it directly. A C++ subclass that should be a Blueprint parent must declare `UCLASS(Blueprintable)`.

### Collision Setup

The constructor configures the actor and the box as follows:

 Setting | Value |
 :--- | :--- |
 `PrimaryActorTick.bCanEverTick` | `true` |
 `bGenerateOverlapEventsDuringLevelStreaming` | `true` |
 `SetGenerateOverlapEvents` | `true` |
 `SetNotifyRigidBodyCollision` | `true` |
 Root component | The box |

The module sets no collision profile and no box extent, so the engine's `UBoxComponent` defaults apply. In stock Unreal Engine these are the `OverlapAllDynamic` profile and a half-extent of 32 units on each axis.

<note>
<code>ComponentHit</code> needs a <b>blocking</b> collision response. With the default overlap-only profile it does not fire. Change the box's collision profile if you need hit events.
</note>

The component pointer is a private `EditDefaultsOnly` property in `Limen|Components`, with `GetCollisionComponent` as its Blueprint getter. C++ subclasses reach the box through the same public getter.

## Lifecycle & Data Flow

### 1. Initialization

1. The constructor creates the box, enables overlap and rigid-body notifications, and makes it the root.
2. `BeginPlay` calls `Super::BeginPlay()` first.
3. If the box is null, it returns.
4. Otherwise it binds `ComponentBeginOverlap`, `ComponentEndOverlap`, and `ComponentHit` with `AddUniqueDynamic`.

Binding happens in `BeginPlay`, so events raised on the box before that point never reach the handlers. The module does not query for actors already inside the volume. Whether such an actor produces a begin-overlap event depends on the engine's initial overlap update.

### 2. Runtime Execution

The box broadcasts its delegate, and the call reaches the most derived override of the matching virtual function. Each base implementation only writes a line to `LogLimenCore` at `Log` verbosity:

 Handler | Log Message |
 :--- | :--- |
 `ComponentBeginOverlap` | `Triggered: OnBeginOverlap` |
 `ComponentEndOverlap` | `Triggered: OnEndOverlap` |
 `ComponentHit` | `Triggered: OnHit` |

Calling `Super` in an override is therefore optional. It affects only logging.

### 3. Teardown

`EndPlay` removes all three bindings with `RemoveDynamic` if the box is valid, then calls `Super::EndPlay`. No further events reach the handlers.

## Decoupling & Extension Points

 Extension Point | How to Use It |
 :--- | :--- |
 `ComponentBeginOverlap` | Override in C++ to react to something entering. |
 `ComponentEndOverlap` | Override in C++ to react to something leaving. |
 `ComponentHit` | Override in C++ to react to a blocking hit. |
 `GetCollisionComponent()` | `BlueprintCallable`. Resize the box, change its collision profile, or bind more listeners to its delegates. |
 `RemoveFromGameplay()` / `AddToGameplay()` | Inherited from `ALimenGameplayActor`. Disable and restore the trigger without destroying it. |

The handlers are `UFUNCTION()` virtuals, not `BlueprintNativeEvent`s, so Blueprint cannot override them. Do not repeat `UFUNCTION()` on an override; Unreal Header Tool rejects it.

## Limitations & Edge Cases

* **No filtering.** Any actor or component whose collision responses allow it can trigger the box. Check `OtherActor` for null and cast it to the type you expect.
* **Repeated events.** Begin overlap is raised per overlapping component pair. An actor with several overlap-generating components can call the handler more than once.
* **No built-in one-shot or cooldown.** Implement it in the subclass, for example with a flag or the inherited `RemoveFromGameplay()`.
* **Runs on every machine.** The handlers have no authority check. In multiplayer, the server and each client evaluate overlaps locally. Guard gameplay changes with `HasAuthority()`.
* **Ticking enabled.** The constructor allows ticking although `ALimenTrigger` has no `Tick` override. Set `PrimaryActorTick.bCanEverTick = false` in a subclass that does not need it, after checking that nothing inherited depends on it.

<!-- TODO: verify whether ALimenGameplayActor relies on actor ticking (LimenCore source, outside this module) -->

## Related

* [Quick Start: Collision Triggers](limen-triggers-quickstart-collision-triggers.md)
* [Notification Triggers](limen-triggers-system-notification-triggers.md)
* [Module Overview](limen-triggers-overview.md)
