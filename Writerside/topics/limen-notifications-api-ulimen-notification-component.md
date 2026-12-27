# ULimenNotificationComponent

 | |
 :--- | :--- |
 **Module** | `LimenNotifications` |
 **Header** | `#include "Components/LimenNotificationComponent.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenNotificationComponent` owns the notification queue and its display timers. Attach it to an `AHUD`-derived owner, then enqueue immutable `FLimenNotification` instances from C++. It advances queued items when display capacity is available and announces each item through `OnNewNotification`; it does not create or remove UMG widgets itself.

The component can keep up to `MaxConsecutiveNotifications` notifications active at once. Pending items are processed in FIFO order. Duplicate filtering, when enabled, is based on the identity of the `FLimenNotification` object, not on equal title/message content.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnNewNotification` | `FNewNotificationDelegate` | Unbound | `BlueprintAssignable` | Dynamic multicast event broadcast with the parameter struct whenever a queued notification begins displaying. |
 `DefaultNotificationDisplayTime` | `float` | `3.f` | `EditDefaultsOnly, Category="Limen|Rules"` | Fallback duration used when the notification does not request a custom duration. If the selected duration is non-finite or not positive, the implementation tries this value and then falls back to 3 seconds. Private component setting. |
 `bIgnoreDuplicate` | `bool` | `true` | `EditDefaultsOnly, Category="Limen|Rules"` | Enables rejection of the same notification instance while it is pending or active. The comparison is by object pointer identity. Private component setting. |
 `MaxConsecutiveNotifications` | `int32` | `6` | `EditDefaultsOnly, Category="Limen|Rules"` | Maximum active notifications tracked at once. A non-positive value prevents queue items from being started. Private component setting. |
 `PendingNotifications` | `TArray<TSharedRef<const FLimenNotification>>` | Empty; reserved to the configured capacity | C++ member (private) | FIFO collection of notifications not yet started. A shared reference keeps each immutable notification alive while queued. |
 `ActiveNotifications` | `TMap<TSharedRef<const FLimenNotification>, FTimerHandle>` | Empty; reserved to the configured capacity | C++ member (private) | Maps each active notification to the timer that ends its display period. |
 `bHasEndedPlay` | `bool` | `false` | C++ member (private) | Set during `EndPlay`; once true, `QueueNotification` ignores further requests. |
 `BoundPlayerController` | `TObjectPtr<APlayerController>` | Not explicitly initialized in the class; assigned when queueing is attempted | `UPROPERTY()` (private) | Cached owning player controller obtained from the owner HUD. The implementation logs if it cannot resolve one, but does not use this pointer to gate queueing or event broadcasts. |

## Functions

### `ULimenNotificationComponent`

```cpp
explicit ULimenNotificationComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** `ObjectInitializer` — Unreal object initializer; defaults to `FObjectInitializer::Get()`.
* **Returns:** No value.
* **Behavior:** Disables component ticking, sets the fallback duration to 3 seconds, enables duplicate filtering, sets active capacity to 6, and reserves queue/map storage for that capacity.

### `EndPlay`

```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** C++ override of `UActorComponent::EndPlay`.
* **Parameters:** `EndPlayReason` — Unreal's reason for ending play; forwarded to the parent implementation.
* **Returns:** No value.
* **Behavior:** Marks the component ended, clears each active notification timer if a world is available, empties the active and pending collections, and then calls `Super::EndPlay`. Later queue requests are ignored.

### `QueueNotification`

```cpp
void QueueNotification(const TSharedRef<const FLimenNotification>& InNotification);
```
* **Specifiers:** C++ only; not a `UFUNCTION`.
* **Parameters:** `InNotification` — a non-null shared reference to the immutable notification to queue.
* **Returns:** No value.
* **Behavior:** Returns immediately after `EndPlay`. Otherwise it resolves the owning player controller, rejects the request if duplicate filtering is enabled and the exact object instance is already pending or active, appends the notification to the FIFO queue, and starts the next queued item if active count is below capacity. A missing player controller is logged but does not stop queueing or notification broadcasts.

### `TryAssignPlayerController`

```cpp
void TryAssignPlayerController();
```
* **Specifiers:** C++ only; protected.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Casts the component owner to `AHUD` and uses `checkf` if that requirement is not met. It caches the HUD's owning player controller and logs a warning if the controller is null; this does not prevent queueing or broadcasting.

### `DisplayNextNotification`

```cpp
void DisplayNextNotification();
```
* **Specifiers:** C++ only; private helper.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Returns if the pending queue is empty. Otherwise it removes the FIFO head, makes it a distinct shared object if that same object is already active (so each activation can have its own map key and timer), and adds it to the active map. It selects the custom duration only when requested, otherwise uses `DefaultNotificationDisplayTime`; an invalid or non-positive selection falls back to a valid positive default, or 3 seconds if the default is also unusable. It schedules a one-shot timer through the owning world and then broadcasts `OnNewNotification` with the notification's parameters.

### `NotificationDisplayTimeReached`

```cpp
void NotificationDisplayTimeReached(const TSharedRef<const FLimenNotification> Notification);
```
* **Specifiers:** C++ only; private timer callback.
* **Parameters:** `Notification` — the active notification whose timer elapsed.
* **Returns:** No value.
* **Behavior:** Removes that notification key from `ActiveNotifications`, compacts the map, then asks `DisplayNextNotification` to start the next pending notification if one exists.

### `IsNotificationDuplicate`

```cpp
bool IsNotificationDuplicate(const TSharedRef<const FLimenNotification>& Test);
```
* **Specifiers:** C++ only; private helper.
* **Parameters:** `Test` — notification instance to check.
* **Returns:** `true` if the exact same object is present in either the pending array or active map; otherwise `false`.
* **Behavior:** Scans both collections and compares the underlying object addresses. It does not use `FLimenNotification::operator==`, so distinct objects with the same title and message are not duplicates.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `FNewNotificationDelegate` / `OnNewNotification` | `void(const FNotificationParams& NotificationParams)` | Broadcast after the selected notification has been removed from the pending queue, added to the active map, and its display timer has been set. |

## Lifecycle & Usage Notes

The component does not tick. It uses the owner's world timer manager and expects to be attached to an `AHUD`-derived actor; queuing on another owner triggers the `checkf`. Display scheduling dereferences `GetWorld()` without a null check, so a valid world is required when a notification is started. `EndPlay` clears active timers and both collections, and queueing cannot restart the component afterward. The component announces content only: a listener must create, populate, and remove any widget.

The notification duration is validated before its timer is scheduled. A custom duration is considered only when `bUseCustomDisplayTime` is true; otherwise the component default is selected. `FLimenNotification` content equality does not affect the component's pointer-based duplicate filter, so separately allocated notifications with identical text are not considered duplicates.

```cpp
#include "Components/LimenNotificationComponent.h"
#include "CppClasses/LimenNotification.h"

void QueueExample(ULimenNotificationComponent* NotificationComponent)
{
    if (!NotificationComponent)
    {
        return;
    }

    FNotificationParams Params;
    Params.NotificationTitle = FText::FromString(TEXT("Objective updated"));
    Params.NotificationMessage = FText::FromString(TEXT("A new objective is available."));

    TSharedRef<const FLimenNotification> Notification = MakeShared<FLimenNotification>(Params);
    NotificationComponent->QueueNotification(Notification);
}
```

## Related
* [HUD Notifications](limen-notifications-system-hud-notifications.md)
* [Quick Start: HUD Notifications](limen-notifications-quickstart-hud-notifications.md)
* [`FNotificationParams`](limen-notifications-api-f-notification-params.md)
* [`FLimenNotification`](limen-notifications-api-flimen-notification.md)