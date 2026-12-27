# ULimenNotificationWidget

 | |
 :--- | :--- |
 **Module** | `LimenNotifications` |
 **Header** | `#include "Widgets/LimenNotificationWidget.h"` |
 **Inherits** | `ULimenWidget` |
 **Reflection** | `UCLASS(Abstract, Blueprintable)` |

## Purpose & Role

`ULimenNotificationWidget` is an abstract UMG base for a project's visual presentation of notification content. It stores a display duration, title, and message, exposes Blueprint getters, and invokes a Blueprint-implementable event after the content is assigned. Subclasses can use that event to update text, play animations, or otherwise render the notification.

The module does not instantiate this widget from `ULimenNotificationComponent`. Project code must react to the component's notification event, create a concrete widget subclass, call `SetNotificationParams`, and manage its visibility and removal.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `WidgetAnimation` | `TObjectPtr<UWidgetAnimation>` | `nullptr` | `BlueprintReadWrite, Category="Limen|Gameplay|Notifications"` | Animation reference exposed to Blueprint. The matching C++ implementation does not read or write this property. Protected. |
 `DisplayTime` | `float` | Not explicitly initialized in this class | `BlueprintGetter=GetDisplayTime, Category="Limen|Notifications"` | Current display duration in seconds. Set by `SetNotificationParams`; private reflected property. |
 `NotificationTitle` | `FText` | Default-constructed | `BlueprintGetter=GetNotificationTitle, Category="Limen|Notifications"` | Current title; private reflected property. |
 `NotificationMessage` | `FText` | Default-constructed | `BlueprintGetter=GetNotificationMessage, Category="Limen|Notifications"` | Current body message; private reflected property. |
 `NotificationTimer` | `FTimerHandle` | Default-constructed | C++ member (private) | Declared timer handle. The matching widget implementation does not access it. |

## Functions

### `ULimenNotificationWidget`

```cpp
explicit ULimenNotificationWidget(const FObjectInitializer& ObjectInitializer);
```
* **Specifiers:** C++ constructor.
* **Parameters:** `ObjectInitializer` — Unreal object initializer; no default argument is declared.
* **Returns:** No value.
* **Behavior:** Calls the parent constructor and sets the widget level to `9`.

### `NativeConstruct`

```cpp
virtual void NativeConstruct() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Calls `Super::NativeConstruct()` and sets the widget's default visible state to `ESlateVisibility::HitTestInvisible`.

### `SetNotificationParams`

```cpp
void SetNotificationParams(const float InDisplayTime, const FText& InNotificationTitle,
                           const FText& InNotificationMessage);
```
* **Specifiers:** C++ only; not a `UFUNCTION`.
* **Parameters:** `InDisplayTime` — display duration in seconds; `InNotificationTitle` — title; `InNotificationMessage` — body message.
* **Returns:** No value.
* **Behavior:** Copies the arguments into the widget's three content fields, then calls `NotificationParamsUpdated` with the newly stored values. It does not start a timer or validate the duration.

### `GetDisplayTime`

```cpp
float GetDisplayTime() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Gameplay|Notifications")`.
* **Parameters:** None.
* **Returns:** The stored display duration.
* **Behavior:** Returns `DisplayTime` without changing it.

### `GetNotificationTitle`

```cpp
FText& GetNotificationTitle();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Gameplay|Notifications", BlueprintPure)`.
* **Parameters:** None.
* **Returns:** A mutable reference to the stored title text.
* **Behavior:** Returns `NotificationTitle` directly.

### `GetNotificationMessage`

```cpp
FText& GetNotificationMessage();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Gameplay|Notifications", BlueprintPure)`.
* **Parameters:** None.
* **Returns:** A mutable reference to the stored body text.
* **Behavior:** Returns `NotificationMessage` directly.

### `GetDelayTime`

```cpp
double GetDelayTime(UWidgetAnimation* InShowAnimation, UWidgetAnimation* InHideAnimation,
                    bool& bIsPositive) const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Gameplay|Notifications|Helpers", BlueprintPure)`.
* **Parameters:** `InShowAnimation` and `InHideAnimation` — optional animation pointers; a null pointer contributes zero seconds. `bIsPositive` — output set according to the calculated delay's sign.
* **Returns:** `DisplayTime` minus the end times of the supplied show and hide animations, treating either null animation as having a zero end time.
* **Behavior:** Reads each non-null animation's `GetEndTime()`, subtracts both durations from `DisplayTime`, and sets `bIsPositive` to false for a negative or negative-zero result, true otherwise. It does not clamp a negative delay.

### `NotificationParamsUpdated`

```cpp
void NotificationParamsUpdated(const float InDisplayTime, const FText& InNotificationTitle,
                               const FText& InNotificationMessage);
```
* **Specifiers:** `UFUNCTION(BlueprintImplementableEvent, Category="Limen|Gameplay|Notifications")`.
* **Parameters:** The newly stored display duration, title, and body message.
* **Returns:** No value.
* **Behavior:** Blueprint extension event called by `SetNotificationParams` after the fields are updated. The base class supplies no native event implementation.

## Lifecycle & Usage Notes

The constructor raises the widget level to 9, and `NativeConstruct` applies hit-test-invisible visibility after parent construction. Call `SetNotificationParams` to populate content; Blueprint subclasses receive each update through `NotificationParamsUpdated`. The widget implementation itself does not schedule the declared `NotificationTimer` or automatically remove the widget when the duration expires.

`GetDelayTime` uses the animation arguments directly and accepts null pointers, which are treated as zero-length animations. It can return a negative value when the two animation durations exceed `DisplayTime`; callers can inspect `bIsPositive` or handle that result themselves.

## Related
* [HUD Notifications](limen-notifications-system-hud-notifications.md)
* [Quick Start: HUD Notifications](limen-notifications-quickstart-hud-notifications.md)
* [`ULimenNotificationComponent`](limen-notifications-api-ulimen-notification-component.md)