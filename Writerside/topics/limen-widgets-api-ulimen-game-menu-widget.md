# ULimenGameMenuWidget

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Widgets/LimenGameMenuWidget.h"` |
 **Inherits** | `ULimenMenuWidget` |
 **Reflection** | `UCLASS(Abstract, Blueprintable)` |

## Purpose & Role

`ULimenGameMenuWidget` extends the player-bound menu with a weak reference to the controller's current pawn. It is the menu base to choose when Blueprint or C++ menu behavior must follow pawn possession and react when that pawn changes.

## Properties

This class declares no reflected properties. It stores its current controller and pawn as private weak references. Its private `BoundPlayerController` name shadows the inherited protected `ULimenMenuWidget::BoundPlayerController` property; the base controller property remains the one read by `GetBoundPlayerController<T>`.

## Functions

### `BindPlayerController`
```cpp
virtual void BindPlayerController(APlayerController* InPlayerController) override;
```
* **Specifiers:** C++ override of the Blueprint-callable parent method
* **Behavior:** Removes the old possession delegate if possible, invokes parent binding, obtains the now-bound controller, binds to its possession-change event and snapshots its pawn. For null/invalid controller it resets the pawn. It then invokes `PawnBoundUpdated` with the current pawn or null.

### `GetBoundPawn`
```cpp
APawn* GetBoundPawn() const;
```
* **Specifiers:** Protected `UFUNCTION(BlueprintCallable, Category="Limen|Game Menu")`
* **Returns:** Current weakly tracked pawn, or `nullptr` if absent/invalid.

### `PawnBoundUpdated`
```cpp
UFUNCTION(BlueprintNativeEvent, Category="Limen|Events")
void PawnBoundUpdated(APawn* NewPawn);
```
* **Specifiers:** Protected `BlueprintNativeEvent`
* **Behavior:** Empty native implementation; called once after binding and on each possession-change callback.

### `PawnBoundUpdated_Implementation`
```cpp
virtual void PawnBoundUpdated_Implementation(APawn* NewPawn) {}
```
* **Specifiers:** Protected C++ Blueprint-event implementation
* **Behavior:** Empty default implementation called when no Blueprint override supplies behavior.

### `PossessedPawnChanged`
```cpp
void PossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);
```
* **Specifiers:** Private `UFUNCTION`
* **Behavior:** Stores `NewPawn` weakly and dispatches `PawnBoundUpdated`; `OldPawn` is not otherwise used.

## Lifecycle & Usage Notes

The class binds the delegate when `BindPlayerController` is called but does not override `NativeDestruct` to remove it. Its weak references do not retain actors. When switching controllers it explicitly removes the old binding before calling the parent method.

## Related
* [Player-Bound Widgets](limen-widgets-system-player-bound-widgets.md)
* [Quick Start: Player-Bound Widgets](limen-widgets-quickstart-player-bound-widgets.md)
* [ULimenMenuWidget](limen-widgets-api-ulimen-menu-widget.md)