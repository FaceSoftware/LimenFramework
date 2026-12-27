# Notification Triggers

 | |
 :--- | :--- |
 **Module** | `LimenTriggers` |
 **Entry Point** | `ALimenNotificationTrigger` (actor in a level) |
 **Dependencies** | `Core`, `CoreUObject`, `Engine`, `LimenCore`, `LimenNotifications` |

## Overview & Problem Solved

Area messages such as location names, warnings, or tutorial prompts would otherwise need a custom actor that finds the entering player's HUD and queues a notification. `ALimenNotificationTrigger` is that actor: a designer places it, types a title and message, and no trigger code is needed.

Use it for a fixed message tied to a place. For messages built from runtime state, queue them yourself through [`ULimenNotificationComponent`](limen-notifications-api-ulimen-notification-component.md), or write your own [collision trigger](limen-triggers-system-collision-triggers.md).

The trigger only queues the notification. Timing, queue limits, duplicate filtering, and presentation belong to the [HUD Notifications](limen-notifications-system-hud-notifications.md) system.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ALimenNotificationTrigger`](limen-triggers-api-a-limen-notification-trigger.md) | Holds one `FNotificationParams` and queues a copy of it on begin overlap. |
 [`ALimenTrigger`](limen-triggers-api-a-limen-trigger.md) | Base class. Owns the box and delegate lifecycle. See [Collision Triggers](limen-triggers-system-collision-triggers.md). |
 [`FNotificationParams`](limen-notifications-api-f-notification-params.md) | The configured content: title, message, and display time. |
 [`FLimenNotification`](limen-notifications-api-flimen-notification.md) | The wrapper created for each dispatch. |
 [`ULimenNotificationComponent`](limen-notifications-api-ulimen-notification-component.md) | Must be on the player's HUD. Receives and queues the notification. |

<!-- TODO: verify the FNotificationParams fields and ULimenNotificationComponent timing behavior described on this page (LimenNotifications source, outside this module) -->

```text
Pawn enters box
    ▼
ALimenNotificationTrigger::ComponentBeginOverlap
    │  Pawn ─► PlayerController ─► HUD ─► ULimenNotificationComponent
    ▼
QueueNotification(new FLimenNotification(Notification))
    ▼
ALimenTrigger::ComponentBeginOverlap (log)
```

The trigger and the HUD hold no references to each other. The component is looked up on every overlap.

### Configuration

 Property | Type | Specifiers | Description |
 :--- | :--- | :--- | :--- |
 `Notification` | `FNotificationParams` | `EditAnywhere, Category="Limen\|Notifications"` | Content sent on each qualifying overlap. |

`Notification` can be edited on a placed instance or in Blueprint class defaults. It is private and not exposed to Blueprint graphs, and there is no C++ accessor, so C++ code (subclasses included) cannot set it directly.

The class is declared `UCLASS(Blueprintable)`. Unlike its parent, it can be placed, spawned, and subclassed in Blueprint.

## Lifecycle & Data Flow

### 1. Initialization

The constructor sets `Notification.DisplayTime` to `0`. It changes nothing else: `bUseCustomDisplayTime` stays `false`, and the title and message start empty. Delegate binding is inherited from `ALimenTrigger::BeginPlay`.

### 2. Runtime Execution

`ComponentBeginOverlap` returns silently at the first check that fails:

1. `OtherActor` must be an `APawn`.
2. The pawn's controller must be a valid `APlayerController`.
3. That controller must have a valid HUD.
4. The HUD must have a `ULimenNotificationComponent`.

If all pass, it creates a new `FLimenNotification` from `Notification`, calls `QueueNotification`, and then calls `ALimenTrigger::ComponentBeginOverlap`, which logs `Triggered: OnBeginOverlap`.

Because the base call comes last, **the log line appears only when the notification was handed to the component**. The trigger does not check the outcome of `QueueNotification`, so the line also appears if the component rejects the notification, for example as a duplicate.

End overlap and hit are not overridden; they only log. Leaving the volume does not dismiss the notification.

### 3. Display Time

With the constructor values, `bUseCustomDisplayTime` is `false`, so the component times the notification with its own `DefaultNotificationDisplayTime`. To set a per-trigger duration, enable `bUseCustomDisplayTime` **and** set `DisplayTime` above zero. If you enable the flag and leave `0`, the component falls back to its default.

<warning>
According to the HUD Notifications documentation, <code>OnNewNotification</code> broadcasts the original parameters, not the duration the component chose. For an unmodified trigger, your listener receives <code>DisplayTime = 0</code>. Do not use that value directly to decide when to remove the widget.
</warning>

<!-- TODO: verify the intent of DisplayTime = 0; it has no effect on queue timing while bUseCustomDisplayTime is false, but it does reach OnNewNotification listeners -->

### 4. Teardown

The class adds no teardown of its own. `ALimenTrigger::EndPlay` releases the delegates. Notifications already queued stay on the HUD component.

## Decoupling & Extension Points

 Extension Point | How to Use It |
 :--- | :--- |
 `Notification` property | Configure content per instance or per Blueprint class. |
 `OnNewNotification` on the HUD component | Present the notification in any UI. |
 Override `ComponentBeginOverlap` | Add conditions before calling `Super`, or extra behavior around it. |
 Box component delegates and actor overlap events | Add Blueprint reactions without C++. |

`Super::ComponentBeginOverlap` returns nothing, so a subclass cannot learn from it whether a notification was queued. Code placed after the `Super` call runs either way.

## Limitations & Edge Cases

* **Player pawns only.** AI pawns, unpossessed pawns, and non-pawn actors are ignored. A vehicle counts only if it is the pawn the player controls.
* **Fires on every entry.** There is no one-shot or cooldown. Re-entering queues again, subject to the component's duplicate filter.
* **Duplicate filtering.** The trigger creates a new `FLimenNotification` instance on each entry. Whether re-entering while the message is still showing is ignored or queued again depends on how the notification component matches duplicates.
* **Several pawn components.** Each overlapping component can raise its own begin event and therefore its own queue request.
* **One component per HUD.** Only the component returned by `GetComponentByClass` receives the notification.
* **Multiplayer.** A HUD exists only on the machine of its local player. A client's own overlap shows its message; other players' pawns have no controller there and are ignored. A dedicated server shows nothing, and a listen server shows messages only for the host. The trigger sends no RPC.

<!-- TODO: verify duplicate matching in ULimenNotificationComponent (LimenNotifications source, outside this module); limen-notifications-system-hud-notifications.md and limen-notifications-api-ulimen-notification-component.md contradict each other -->

## Related

* [Quick Start: Notification Triggers](limen-triggers-quickstart-notification-triggers.md)
* [Collision Triggers](limen-triggers-system-collision-triggers.md)
* [HUD Notifications](limen-notifications-system-hud-notifications.md)
* [Module Overview](limen-triggers-overview.md)
