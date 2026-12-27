# LimenNotifications

 | |
 :--- | :--- |
 **Plugin** | `LimenCore` |
 **Module** | `LimenNotifications` |
 **Type** | `Runtime` |
 **Loading Phase** | `Default` |
 **Public Dependencies** | `Core`, `CoreUObject`, `Engine`, `UMG`, `LimenWidgets`, `LimenSaveSystem` |
 **Private Dependencies** | `Slate`, `SlateCore`, `LimenCore` |

## Overview

`LimenNotifications` provides local, on-screen gameplay notifications made of a title, a message, and a display time. It has two parts:

* `ULimenNotificationComponent`, an actor component placed on an `AHUD`. It queues notifications, limits how many are active at once, rejects duplicates, times each one, and announces it through `OnNewNotification`.
* `ULimenNotificationWidget`, an abstract UMG base class that stores the content of one notification and hands it to Blueprint for layout.

<note>
The module does not connect these two parts. Your project must listen to <code>OnNewNotification</code>, create the widget, pass it the content, and remove it from the screen.
</note>

`QueueNotification` and `SetNotificationParams` are not `UFUNCTION`s, so the integration requires C++. Widget layout and visuals can be authored in Blueprint.

## Systems

* [HUD Notifications](limen-notifications-system-hud-notifications.md): queueing, timing, duplicate filtering, and widget presentation.

## Quick Start

* [HUD Notifications](limen-notifications-quickstart-hud-notifications.md): show your first notification from a custom HUD.

## API Reference

 Type | Kind | Header |
 :--- | :--- | :--- |
 [`ULimenNotificationComponent`](limen-notifications-api-ulimen-notification-component.md) | Actor component | `Components/LimenNotificationComponent.h` |
 [`FNotificationParams`](limen-notifications-api-f-notification-params.md) | `USTRUCT(BlueprintType)` | `CppClasses/LimenNotification.h` |
 [`FLimenNotification`](limen-notifications-api-flimen-notification.md) | Plain C++ class | `CppClasses/LimenNotification.h` |
 [`ULimenNotification`](limen-notifications-api-ulimen-notification.md) | Empty placeholder `UCLASS` | `CppClasses/LimenNotification.h` |
 [`ULimenNotificationWidget`](limen-notifications-api-ulimen-notification-widget.md) | Abstract widget | `Widgets/LimenNotificationWidget.h` |
 [`FLimenNotificationsModule`](limen-notifications-api-flimen-notifications-module.md) | Module interface (empty startup and shutdown) | `LimenNotifications.h` |

## Automated Tests

The module contains three automation tests in `Private/Tests/`, compiled when `WITH_DEV_AUTOMATION_TESTS` is set:

 Test | Covers |
 :--- | :--- |
 `Limen.Core.Notifications.QueueTimingAndDuplicates` | FIFO order, custom display time, duplicate rejection, and re-queueing after expiry. |
 `Limen.Core.Notifications.InvalidDurationAndTeardown` | Fallback for a zero display time, cleanup on `EndPlay`, and rejection of later calls. |
 `Limen.Core.Notifications.RepeatedInstanceCapacity` | With duplicate filtering off, each activation of one shared instance takes its own slot and timer. |
