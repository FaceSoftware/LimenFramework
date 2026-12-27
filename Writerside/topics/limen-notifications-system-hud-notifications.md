# HUD Notifications

 | |
 :--- | :--- |
 **Module** | `LimenNotifications` |
 **Entry Point** | `ULimenNotificationComponent` (attached to an `AHUD`) |
 **Dependencies** | Public: `Core`, `CoreUObject`, `Engine`, `UMG`, `LimenWidgets`, `LimenSaveSystem`. Private: `Slate`, `SlateCore`, `LimenCore` |

## Overview & Problem Solved

Gameplay code often raises several messages in a short time, such as pickups, unlocks, or warnings. This system keeps them from flooding the screen: it holds them in a first-in, first-out queue, keeps a limited number active, gives each one a display time, and by default drops a message that is already waiting or showing.

Use it for short, transient, local messages that expire on their own. It has no API to dismiss, update, prioritize, or clear a notification, and no notification history. If you need any of those, you have to build it outside this module.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenNotificationComponent`](limen-notifications-api-ulimen-notification-component.md) | Owns the pending queue, the active set, and one timer per active notification. Broadcasts `OnNewNotification`. |
 [`FNotificationParams`](limen-notifications-api-f-notification-params.md) | Blueprint-visible data: `bUseCustomDisplayTime`, `DisplayTime`, `NotificationTitle`, `NotificationMessage`. |
 [`FLimenNotification`](limen-notifications-api-flimen-notification.md) | Read-only C++ wrapper around `FNotificationParams`. The queue stores it as `TSharedRef<const FLimenNotification>`. |
 [`ULimenNotificationWidget`](limen-notifications-api-ulimen-notification-widget.md) | Abstract `ULimenWidget` subclass that holds one notification's content for Blueprint to display. |
 [`ULimenNotification`](limen-notifications-api-ulimen-notification.md) | Empty, abstract, hidden `UObject`. It exists only so Unreal Header Tool generates the header, and has no runtime role. |
 [`FLimenNotificationsModule`](limen-notifications-api-flimen-notifications-module.md) | Module interface. `StartupModule` and `ShutdownModule` are empty. |

```text
Gameplay C++
    │  QueueNotification(TSharedRef<const FLimenNotification>)
    ▼
ULimenNotificationComponent      (on AHUD: queue, cap, duplicate filter, timers)
    │  OnNewNotification(const FNotificationParams&)
    ▼
Your listener                    (not provided by the module)
    │  SetNotificationParams(DisplayTime, Title, Message)
    ▼
ULimenNotificationWidget subclass  →  NotificationParamsUpdated (Blueprint)
```

The component has no reference to any widget class, and the widget has no reference to the component.

### Component Settings

All three settings are private `EditDefaultsOnly` properties in the `Limen|Rules` category. Change them in the Details panel of a Blueprint's component defaults. There are no C++ setters or getters.

 Setting | Default | Effect |
 :--- | :--- | :--- |
 `DefaultNotificationDisplayTime` | `3.0` | Seconds used when a notification has no custom time, or its custom time is invalid. |
 `bIgnoreDuplicate` | `true` | Drop a notification that matches a pending or active one. |
 `MaxConsecutiveNotifications` | `6` | Maximum number of notifications active at the same time. |

<warning>
With the default settings, up to <b>six</b> notifications are active at once. Your UI must be able to show several widgets, or you must set <code>MaxConsecutiveNotifications</code> to <code>1</code> to show one at a time.
</warning>

## Lifecycle & Data Flow

### 1. Initialization

The component is owned by the HUD actor, so there is one queue per HUD. The constructor disables ticking, applies the default settings, and reserves room for six entries in both containers. The component has no `BeginPlay` logic and does not bind to anything, so it accepts notifications before `BeginPlay`.

### 2. Runtime Execution

#### Queueing

`QueueNotification` runs these steps:

1. Returns silently if `EndPlay` has already run.
2. Calls `TryAssignPlayerController`, which casts the owner to `AHUD` and caches its owning player controller. A non-HUD owner fails a `checkf`. A missing controller logs a warning to `LogLimenCore`.
3. If `bIgnoreDuplicate` is set and the notification is a duplicate, logs a warning and returns.
4. Appends the notification to the pending queue and logs the pending count.
5. If fewer than `MaxConsecutiveNotifications` are active, calls `DisplayNextNotification`.

A missing controller does not stop the call. The notification is still queued, timed, and broadcast, and the warning says that listeners which need a player controller may not display it. The component does not use the cached controller anywhere else.

#### Duplicate Detection

A notification is a duplicate when its **title and message** match a pending or active entry. `TSharedRef::Get()` returns a reference and `TSharedPtr::Get()` returns a pointer, so the comparison in `IsNotificationDuplicate` resolves to `FLimenNotification::operator==`, which compares the two texts.

* Two separately created instances with the same title and message are duplicates.
* The display time is not compared.
* The comparison uses `FText::ToString()` and `FString` equality, which ignores case.
* Once a notification expires, the same content can be queued again.

<!-- TODO: verify intended duplicate semantics; the header comment on IsNotificationDuplicate says "pointer identity", but the implementation compares title and message -->

#### Display

`DisplayNextNotification` does nothing if the queue is empty. Otherwise it:

1. Removes the oldest pending entry and adds it to the active map. The map is keyed by instance, so if that same instance is already active (possible when `bIgnoreDuplicate` is `false`), a copy is made first. Each activation therefore has its own slot and timer and counts toward the limit.
2. Chooses the display time:
   * the notification's `DisplayTime` if `bUseCustomDisplayTime` is set, otherwise `DefaultNotificationDisplayTime`;
   * if that value is not finite or is zero or less, `DefaultNotificationDisplayTime`;
   * if the default is also unusable, `3.0`.
3. Starts a one-shot world timer for that entry.
4. Broadcasts `OnNewNotification` with the notification's `FNotificationParams`.

The broadcast happens synchronously, after the entry is active and its timer is set. When there is spare capacity, listeners run before `QueueNotification` returns.

<note>
The broadcast carries the <b>original</b> parameters, not the chosen display time. If <code>bUseCustomDisplayTime</code> is <code>false</code> or the value is invalid, <code>DisplayTime</code> in the payload can differ from how long the component keeps the notification active.
</note>

#### Expiry

When a timer fires, the component removes the entry, compacts the map while keeping its order, and displays the next pending notification. **No delegate fires on expiry.** The listener must hide or remove its widget using its own timer or animation.

Timers belong to the world's timer manager, so display time follows game time: it stops while the game is paused and is affected by time dilation.

#### Widget Presentation

Your listener passes the content to `ULimenNotificationWidget`, which behaves as follows:

* The constructor calls `SetWidgetLevel(9)`, intended to draw notifications above other widgets.
* `NativeConstruct` calls `Super::NativeConstruct`, then `SetDefaultVisibleState(ESlateVisibility::HitTestInvisible)`, so the notification does not block input.
* `SetNotificationParams` stores the display time, title, and message, then calls the `NotificationParamsUpdated` Blueprint event.
* Blueprint subclasses can read the stored values through `GetDisplayTime`, `GetNotificationTitle`, and `GetNotificationMessage`.

<!-- TODO: verify what SetWidgetLevel and SetDefaultVisibleState do in ULimenWidget (LimenWidgets module, outside the scope of this page) -->

The widget does **not** hide itself. It declares a private `NotificationTimer` handle, but no code uses it. The protected `WidgetAnimation` property is also not used by any C++ code in this module.

`GetDelayTime` is a protected helper for subclasses. It returns the time left to hold a notification after subtracting the show and hide animations passed to it:

```text
DelayTime = DisplayTime - (InShowAnimation end time + InHideAnimation end time)
```

A null animation counts as zero seconds. `bIsPositive` is `true` when the result is zero or greater. The result is not clamped, so it is negative when the animations are longer than the display time. The helper reads the stored `DisplayTime`, so call it after the content has been set.

### 3. Teardown

`EndPlay` marks the component as ended, clears every active timer, empties both containers, and calls `Super::EndPlay`. The ended flag is never reset, so later `QueueNotification` calls are ignored. No delegate fires for the discarded notifications, and the component does not touch any widget.

## Decoupling & Extension Points

 Extension Point | How to Use It |
 :--- | :--- |
 `OnNewNotification` | Bind from C++ or Blueprint to present notifications in any UI, play audio, or record them. It is the component's only output. |
 `NotificationParamsUpdated` | `BlueprintImplementableEvent` for applying the content to a widget layout. |
 Blueprint subclass or component defaults | Tune the three component settings. |
 `ULimenNotificationWidget` subclass | Define the visual design. The base class is abstract. |

The component exposes no virtual hooks for changing queue order, duplicate rules, or timing. `TryAssignPlayerController` is protected but not virtual, and the cached controller is private.

## Limitations & Edge Cases

* **C++ producers only.** `QueueNotification` is not Blueprint-callable. To queue from Blueprint, add a `UFUNCTION(BlueprintCallable)` wrapper in your project.
* **C++ widget input only.** `SetNotificationParams` is also not Blueprint-callable.
* **HUD owner required.** The `checkf` reports a wrong owner only where checks are compiled in. Without checks, the null HUD pointer is dereferenced.
* **Local only.** The component replicates nothing. In multiplayer, send the data to the owning client, for example with a client RPC, and queue it there.
* **Game thread only.** The containers have no synchronization, and timers and delegates run on the game thread.
* **Unbounded queue.** Nothing limits the number of pending notifications.
* **Non-positive limit.** If `MaxConsecutiveNotifications` is zero or less, nothing is displayed and the queue keeps growing.
* **Unused dependency.** `LimenSaveSystem` is a public dependency, but no source file in this module references it.

## Related

* [Quick Start: HUD Notifications](limen-notifications-quickstart-hud-notifications.md)
* [Module Overview](limen-notifications-overview.md)
