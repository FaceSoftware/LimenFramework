# ALimenNotificationTrigger

 | |
 :--- | :--- |
 **Module** | `LimenTriggers` |
 **Header** | `#include "Triggers/LimenNotificationTrigger.h"` |
 **Inherits** | `ALimenTrigger` |
 **Reflection** | `UCLASS(Blueprintable)` |

## Purpose & Role

`ALimenNotificationTrigger` is the concrete, Blueprintable trigger that queues a configured notification for a player when that player's pawn begins overlapping its inherited box volume. It specializes `ALimenTrigger`'s begin-overlap callback and only queues the notification when the overlapping actor is a pawn with a valid player controller, HUD, and `ULimenNotificationComponent` on that HUD.

The trigger does not create a HUD or notification component and does not provide a fallback display path. Place or derive this actor where a notification should be offered, configure its `Notification` property, and ensure the entering player's HUD has the notification component.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Notification` | `FNotificationParams` | `DisplayTime` is set to `0.f` by the constructor; other member defaults are defined by `FNotificationParams` | `EditAnywhere, Category="Limen|Notifications"` | Parameters copied into a new `FLimenNotification` for each qualifying overlap, then passed to the player's HUD notification component. |

## Functions

### `ALimenNotificationTrigger`

```cpp
ALimenNotificationTrigger();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets `Notification.DisplayTime` to `0.f`. The collision component and its event binding are provided by `ALimenTrigger`.

### `ComponentBeginOverlap`

```cpp
virtual void ComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                   UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                   const FHitResult& SweepResult) override;
```
* **Specifiers:** Protected C++ override; inherits the `UFUNCTION()` declaration from `ALimenTrigger`
* **Parameters:** The overlap event data from the inherited box component. `OtherActor` is examined as a possible pawn; the remaining values are forwarded to the base handler on success.
* **Returns:** None.
* **Behavior:** Casts `OtherActor` to `APawn` and returns if it is not a pawn. It then obtains and validates the pawn's `APlayerController`, obtains and validates that controller's HUD, and looks up a `ULimenNotificationComponent` on the HUD. If any check fails, the method returns without queueing a notification and without calling the base overlap handler. If all checks pass, it creates a shared `FLimenNotification` initialized from `Notification`, queues it on the HUD component, and calls `Super::ComponentBeginOverlap` with the original overlap arguments.

## Lifecycle & Usage Notes

The parent class creates the box volume and binds its overlap callback during `BeginPlay`; therefore this override runs through that inherited delegate binding. Non-pawn actors, pawns without a valid player controller, and controllers without a valid HUD or notification component are ignored. Successful notification queueing is specific to the entering pawn's controller HUD. `DisplayTime` is initialized to zero by the constructor and can be changed through the editable `Notification` property.

Configure the actor's `Notification` in its defaults or instance properties, then verify at runtime with a possessed player pawn and a HUD containing `ULimenNotificationComponent`. No notification is queued when any of those runtime prerequisites is missing.

## Related
* [Notification Triggers](limen-triggers-system-notification-triggers.md)
* [Quick Start: Notification Triggers](limen-triggers-quickstart-notification-triggers.md)
* [LimenTriggers Module Overview](limen-triggers-overview.md)
* [`ALimenTrigger` API Reference](limen-triggers-api-a-limen-trigger.md)