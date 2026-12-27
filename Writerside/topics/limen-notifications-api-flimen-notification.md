# FLimenNotification

 | |
 :--- | :--- |
 **Module** | `LimenNotifications` |
 **Header** | `#include "CppClasses/LimenNotification.h"` |
 **Inherits** | None |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenNotification` is the non-reflected wrapper stored by the notification component. It owns a copy of an `FNotificationParams` value and exposes read-only accessors and conversion back to that value type. The component stores shared references to const instances so that a notification remains alive while pending and while its timer is active.

This wrapper does not schedule or display anything itself. Construct one from the desired parameter struct, then pass a `TSharedRef<const FLimenNotification>` to `ULimenNotificationComponent::QueueNotification`.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Params` | `FNotificationParams` | Default-constructed parameter values | C++ member (private) | Stores the copied custom-duration flag, duration, title, and message. It is initialized by the default constructor or populated by the parameter-taking constructor. |

## Functions

### `FLimenNotification`

```cpp
FLimenNotification() = default;
explicit FLimenNotification(const FNotificationParams& InNotificationParams);
```
* **Specifiers:** C++ constructors; the parameter-taking constructor is `explicit`.
* **Parameters:** `InNotificationParams` — the value whose four fields are copied.
* **Returns:** No value.
* **Behavior:** The default constructor leaves `Params` at its member defaults. The parameter-taking constructor copies `bUseCustomDisplayTime`, `DisplayTime`, `NotificationTitle`, and `NotificationMessage`.

### `~FLimenNotification`

```cpp
~FLimenNotification();
```
* **Specifiers:** C++ destructor.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Has an empty implementation; it performs no additional cleanup.

### `UseCustomDisplayTime`

```cpp
bool UseCustomDisplayTime() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The stored `Params.bUseCustomDisplayTime` value.
* **Behavior:** Does not modify the notification.

### `GetDisplayTime`

```cpp
float GetDisplayTime() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The stored duration in seconds, regardless of whether custom duration is enabled.
* **Behavior:** Returns `Params.DisplayTime` without validation; the component validates it before scheduling a timer.

### `GetNotificationTitle`

```cpp
const FText& GetNotificationTitle() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** A const reference to the stored title.
* **Behavior:** Returns the title without copying it.

### `GetNotificationMessage`

```cpp
const FText& GetNotificationMessage() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** A const reference to the stored body message.
* **Behavior:** Returns the message without copying it.

### `operator==`

```cpp
bool operator==(const FLimenNotification* Other) const;
```
* **Specifiers:** C++ equality operator.
* **Parameters:** `Other` — pointer to the notification compared with this instance. The implementation does not check for null.
* **Returns:** `true` when the `ToString()` values of both titles and both messages match; otherwise `false`.
* **Behavior:** Compares only title and message text. It ignores custom-duration and duration fields and dereferences `Other`, so callers must provide a valid pointer. The component's duplicate check does not use this operator; it checks object identity instead.

### `operator FNotificationParams`

```cpp
explicit operator FNotificationParams() const;
```
* **Specifiers:** Explicit C++ conversion operator.
* **Parameters:** None.
* **Returns:** A copy of the stored parameter struct.
* **Behavior:** Delegates to `GetParameters()` and returns the resulting value.

### `GetParameters`

```cpp
const FNotificationParams& GetParameters() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** A const reference to the stored parameter struct.
* **Behavior:** Provides read-only access to the complete payload without copying it.

## Lifecycle & Usage Notes

The type has ordinary C++ value storage and no UObject or Blueprint lifecycle. When used in the component queue, it is held through `TSharedRef<const FLimenNotification>`; retain a shared reference for as long as a caller needs to keep the instance alive. Its equality operator is content-based for title/message only, while component duplicate rejection is pointer-based.

## Related
* [HUD Notifications](limen-notifications-system-hud-notifications.md)
* [Quick Start: HUD Notifications](limen-notifications-quickstart-hud-notifications.md)
* [`FNotificationParams`](limen-notifications-api-f-notification-params.md)
* [`ULimenNotificationComponent`](limen-notifications-api-ulimen-notification-component.md)