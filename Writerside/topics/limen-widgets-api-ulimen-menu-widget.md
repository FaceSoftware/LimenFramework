# ULimenMenuWidget

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Widgets/LimenMenuWidget.h"` |
 **Inherits** | `ULimenWidget` |
 **Reflection** | `UCLASS(Abstract, Blueprintable)` |

## Purpose & Role

`ULimenMenuWidget` is the abstract base for menus associated with a player controller. Binding sets the owning player, recursively binds child widgets that are also `ULimenMenuWidget`, and then notifies the Blueprint hook. Its constructor places menus at viewport Z-order `10` and uses visible/collapsed visibility states.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `BoundPlayerController` | `TObjectPtr<APlayerController>` | `nullptr` until bound | `BlueprintReadOnly, Category="Limen|Menus|Player Controller"` | Controller assigned by `BindPlayerController`; also used as the widget's owning player. |

## Functions

### `ULimenMenuWidget`
```cpp
explicit ULimenMenuWidget(const FObjectInitializer& ObjectInitializer);
```
* **Specifiers:** C++ constructor
* **Behavior:** Configures visible/collapsed default states and viewport widget level `10`.

### `BindPlayerController`
```cpp
virtual void BindPlayerController(APlayerController* InPlayerController);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Menus|Player Controller")`
* **Parameters:** Controller to associate with this menu; the code does not reject null.
* **Behavior:** Calls `SetOwningPlayer`, retrieves child widgets from `WidgetTree`, recursively binds children whose class derives from `ULimenMenuWidget`, stores the controller, and calls `PlayerControllerBound`. The implementation assumes `WidgetTree` is available.

### `GetBoundPlayerController<T>`
```cpp
template <typename T = APlayerController> T* GetBoundPlayerController() const;
```
* **Specifiers:** Public inline C++ template
* **Parameters:** `T` must derive from `APlayerController`.
* **Returns:** The stored controller cast with `CastChecked` using `NullAllowed`; returns null when no controller was bound and asserts if a non-null controller cannot be cast to `T`.

### `PlayerControllerBound`
```cpp
UFUNCTION(BlueprintNativeEvent, Category="Limen|Menus|Player Controller")
void PlayerControllerBound(APlayerController* InPlayerController);
```
* **Specifiers:** Protected `BlueprintNativeEvent`
* **Behavior:** Empty native implementation invoked after the controller and nested menus are bound.

### `PlayerControllerBound_Implementation`
```cpp
virtual void PlayerControllerBound_Implementation(APlayerController* InPlayerController) {}
```
* **Specifiers:** Protected C++ Blueprint-event implementation
* **Behavior:** Empty default implementation called when no Blueprint override supplies behavior.

## Lifecycle & Usage Notes

This class does not subscribe to possession changes; use `ULimenGameMenuWidget` when pawn tracking is needed. The child traversal and owner-player assignment occur in the call to `BindPlayerController`, so bind after the widget tree is constructed.

## Related
* [Player-Bound Widgets](limen-widgets-system-player-bound-widgets.md)
* [Quick Start: Player-Bound Widgets](limen-widgets-quickstart-player-bound-widgets.md)
* [ULimenWidget](limen-widgets-api-ulimen-widget.md)