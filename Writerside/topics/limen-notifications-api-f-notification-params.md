# FNotificationParams

 | |
 :--- | :--- |
 **Module** | `LimenNotifications` |
 **Header** | `#include "CppClasses/LimenNotification.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FNotificationParams` is the reflected value type that carries a notification's optional display duration, title, and message. It is the payload broadcast by `ULimenNotificationComponent::OnNewNotification` and the input copied by `FLimenNotification`. Blueprint and editor code can read or write each field; the component uses `bUseCustomDisplayTime` to decide whether `DisplayTime` overrides its configured default.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `bUseCustomDisplayTime` | `bool` | `false` | `EditAnywhere, BlueprintReadWrite` | Selects whether the component should use this struct's `DisplayTime`; when false, the component's `DefaultNotificationDisplayTime` is selected instead. |
 `DisplayTime` | `float` | `3.f` | `EditAnywhere, BlueprintReadWrite` | Requested display duration in seconds. When custom duration is selected, the component still falls back if this value is non-finite or not positive. |
 `NotificationTitle` | `FText` | `FText()` | `EditAnywhere, BlueprintReadWrite` | Localizable title text for the notification. |
 `NotificationMessage` | `FText` | `FText()` | `EditAnywhere, BlueprintReadWrite` | Localizable body text for the notification. |

## Lifecycle & Usage Notes

This struct has no custom methods or lifecycle behavior. `FLimenNotification` copies all four fields when constructed from it, so subsequent edits to the source struct do not mutate that wrapper's stored parameters.

```cpp
FNotificationParams Params;
Params.bUseCustomDisplayTime = true;
Params.DisplayTime = 5.f;
Params.NotificationTitle = FText::FromString(TEXT("Saved"));
Params.NotificationMessage = FText::FromString(TEXT("Progress was saved."));

FLimenNotification Notification(Params);
```

## Related
* [HUD Notifications](limen-notifications-system-hud-notifications.md)
* [Quick Start: HUD Notifications](limen-notifications-quickstart-hud-notifications.md)
* [`FLimenNotification`](limen-notifications-api-flimen-notification.md)
* [`ULimenNotificationComponent`](limen-notifications-api-ulimen-notification-component.md)