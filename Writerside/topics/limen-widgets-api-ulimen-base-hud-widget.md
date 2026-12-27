# ULimenBaseHudWidget

 | |
 :--- | :--- |
 **Module** | `LimenWidgets` |
 **Header** | `#include "Widgets/LimenBaseHudWidget.h"` |
 **Inherits** | `ULimenWidget` |
 **Reflection** | `UCLASS(Abstract, Blueprintable, BlueprintType)` |

## Purpose & Role

`ULimenBaseHudWidget` is an abstract HUD-oriented `ULimenWidget` base that binds to a player controller, tracks its currently possessed pawn, and exposes controller/pawn change hooks to derived C++ and Blueprint classes. Use it for HUD widgets that need to react to possession changes rather than repeatedly querying the controller.

## Properties

This class declares no `UPROPERTY` members. It keeps controller and pawn references as weak pointers and clears them during destruction.

## Functions

### `ULimenBaseHudWidget`
```cpp
explicit ULimenBaseHudWidget(const FObjectInitializer& ObjectInitializer);
```
* **Specifiers:** C++ constructor
* **Behavior:** Sets viewport level to `1`, shown visibility to `HitTestInvisible`, hidden visibility to `Collapsed`, and applies the shown state internally.

### `BindPlayerController`
```cpp
virtual void BindPlayerController(APlayerController* InPlayerController);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Menus|Player Controller")`
* **Parameters:** Accepts a controller or `nullptr` to unbind.
* **Behavior:** Removes the prior controller's possession delegate, stores the new controller weakly, calls `PlayerControllerBound`, binds to `OnPossessedPawnChanged` if valid, snapshots its current pawn, then calls `PawnBoundUpdated` with the pawn or null.

### `NativeDestruct`
```cpp
virtual void NativeDestruct() override;
```
* **Specifiers:** Protected lifecycle override
* **Behavior:** Removes the possession delegate if the controller remains valid, resets controller and pawn references, and calls the parent implementation.

### `PlayerControllerBound`
```cpp
UFUNCTION(BlueprintNativeEvent, Category="Limen|Menus|Player Controller")
void PlayerControllerBound(APlayerController* InPlayerController);
```
* **Specifiers:** Protected `BlueprintNativeEvent`
* **Behavior:** The native implementation is empty. Unreal invokes it during `BindPlayerController` after the stored controller has been updated and before pawn notification.

### `PlayerControllerBound_Implementation`
```cpp
virtual void PlayerControllerBound_Implementation(APlayerController* InPlayerController) {}
```
* **Specifiers:** Protected C++ Blueprint-event implementation
* **Behavior:** Empty default implementation called when no Blueprint override supplies behavior.

### `PawnBoundUpdated`
```cpp
UFUNCTION(BlueprintNativeEvent, Category="Limen|Events")
void PawnBoundUpdated(APawn* NewPawn);
```
* **Specifiers:** Protected `BlueprintNativeEvent`
* **Behavior:** The native implementation is empty. It is called after initial binding and whenever the controller reports a changed pawn.

### `PawnBoundUpdated_Implementation`
```cpp
virtual void PawnBoundUpdated_Implementation(APawn* NewPawn) {}
```
* **Specifiers:** Protected C++ Blueprint-event implementation
* **Behavior:** Empty default implementation called when no Blueprint override supplies behavior.

### `GetBoundPlayerController`
```cpp
APlayerController* GetBoundPlayerController() const;
```
* **Specifiers:** Protected C++ only
* **Returns:** The current controller if its weak pointer remains valid, otherwise `nullptr`.

## Lifecycle & Usage Notes

Call `BindPlayerController` when the owning UI knows which local controller it represents. Rebinding safely removes the old possession callback first. Both tracked actors are weak references; this widget does not keep either alive. `NativeDestruct` unsubscribes, so a later reconstruction must bind again.

## Related
* [Player-Bound Widgets](limen-widgets-system-player-bound-widgets.md)
* [Quick Start: Player-Bound Widgets](limen-widgets-quickstart-player-bound-widgets.md)
* [ULimenWidget](limen-widgets-api-ulimen-widget.md)