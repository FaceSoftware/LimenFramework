# ULimenMenuWrapperWidget

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Widgets/LimenMenuWrapperWidget.h"` |
 **Inherits** | `ULimenGameMenuWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenMenuWrapperWidget` is a concrete game-menu wrapper that delays its initialization event until both controller binding and pawn binding have each notified the class. It is useful for a menu whose setup depends on both pieces of player context; it does not itself construct a child menu or change input mode.

## Properties

This class declares no reflected properties. It uses a private `uint8 NumChecks` counter initialized to zero.

## Functions

### `ULimenMenuWrapperWidget`
```cpp
ULimenMenuWrapperWidget();
```
* **Specifiers:** C++ constructor
* **Behavior:** Initializes the readiness callback counter to zero.

### `ReturnToGame`
```cpp
UFUNCTION(BlueprintCallable)
virtual void ReturnToGame();
```
* **Specifiers:** Protected Blueprint-callable virtual
* **Behavior:** Base implementation is empty. The header comment describes intended close/input behavior, but the code does not implement it. <!-- BUG: ReturnToGame has no implementation, so calling it does not close the menu or change input mode. -->

### `PlayerControllerBound_Implementation`
```cpp
virtual void PlayerControllerBound_Implementation(APlayerController* InPlayerController) override;
```
* **Specifiers:** Protected override for a `BlueprintNativeEvent`
* **Behavior:** Calls the parent implementation and checks readiness.

### `PawnBoundUpdated_Implementation`
```cpp
virtual void PawnBoundUpdated_Implementation(APawn* NewPawn) override;
```
* **Specifiers:** Protected override for a `BlueprintNativeEvent`
* **Behavior:** Calls the parent implementation and checks readiness. The value itself is not used by this class.

### `OnWidgetInitialized`
```cpp
UFUNCTION(BlueprintNativeEvent)
void OnWidgetInitialized();
```
* **Specifiers:** Protected `BlueprintNativeEvent`
* **Behavior:** Empty native implementation, called by the internal check once its counter reaches exactly two.

### `OnWidgetInitialized_Implementation`
```cpp
void OnWidgetInitialized_Implementation() {}
```
* **Specifiers:** Protected C++ Blueprint-event implementation
* **Behavior:** Empty default implementation called when no Blueprint override supplies behavior.

### `CheckInitialization_Internal`
```cpp
void CheckInitialization_Internal();
```
* **Specifiers:** Private C++ helper
* **Behavior:** Increments `NumChecks` and invokes `OnWidgetInitialized` only when the new value equals `2`. Each binding callback therefore contributes one readiness signal; repeated calls beyond the second do not trigger it again.

## Lifecycle & Usage Notes

The readiness signal is based on callback count, not on checking the validity of the controller or pawn. Binding with a null controller still causes both parent callbacks to be dispatched by the game-menu binding flow, so the wrapper's event can still fire with a null pawn/controller.

## Related
* [Player-Bound Widgets](limen-widgets-system-player-bound-widgets.md)
* [Quick Start: Player-Bound Widgets](limen-widgets-quickstart-player-bound-widgets.md)
* [ULimenGameMenuWidget](limen-widgets-api-ulimen-game-menu-widget.md)