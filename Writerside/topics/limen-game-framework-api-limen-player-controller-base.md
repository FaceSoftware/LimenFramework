# ALimenPlayerControllerBase

 | |
 :--- | :--- |
 **Module** | `LimenGameFramework` |
 **Header** | `#include "PlayerController/LimenPlayerControllerBase.h"` |
 **Inherits** | `APlayerController` |
 **Reflection** | `UCLASS(Blueprintable)` |

## Purpose & Role

`ALimenPlayerControllerBase` coordinates Limen HUD widgets, input routing, pause requests, visibility checks, and pawn/view-target transitions. It stores a weak Limen HUD reference, provides local-player lookup, and exposes native pause/unpause delegates rather than pausing the world itself. Use it as the project's player controller when the HUD and gameplay code consume these hooks; subclasses can implement the currently empty pawn/widget binding and view-target transition hooks.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnUnPauseRequested` | `FLimenPlayerControllerDelegate` | No listeners | Public native delegate instance | Broadcast when `RequestUnPause` is called while the world is paused. |
| `OnPauseRequested` | `FPauseRequestDelegate` | No listeners | Public native delegate instance | Broadcast with this controller and an `EPauseReason` when `RequestPause` is called while the world is not paused. |
| `LimenBaseHUD` | `TWeakObjectPtr<ALimenBaseHUD>` | Unset | Protected, C++ only | Cached weak reference assigned after the client HUD is created and used for widget refresh/bind calls. |
| `bPawnBeginPlayBound` | `bool` | `false` | Private, C++ only | Initialized in the constructor; the current implementation does not read or update it elsewhere. |
| `CurrentInputMode` | `ELimenInputMode` | `Undefined` | Private, C++ only | Current Limen input-mode cache updated by the Limen-specific setters. |
| `MouseYawMultiplier` | `float` | `1.f` | Private, C++ only | Multiplier applied to `AddYawInput`; no setter is declared in this class. |
| `MousePitchMultiplier` | `float` | `1.f` | Private, C++ only | Multiplier applied to `AddPitchInput`; no setter is declared in this class. |
| `ViewTargetTransitionTimerHandle` | `FTimerHandle` | Default initialized | Private, C++ only | Timer handle used to defer the blend-complete hook until the requested blend time elapses. |
| `LoadingScreenVisibilityChangedDelegateHandle` | `FDelegateHandle` | Default initialized | Private, C++ only | Declared storage for a loading-screen visibility delegate handle; not used by this implementation. |

### Public enum types

`EPauseReason` is a reflected `UENUM()` with values `Undefined`, `PauseMenu`, `GameMenu`, `Notification`, and `Other`; callers use it to identify pause-request context. `ELimenInputMode` is a native, non-`UENUM` enum with `Undefined`, `Game`, `UI`, and `UIOnly`, describing the cached Limen input routing mode.

## Functions

### `GetLimenPlayerControllerBase`

```cpp
UFUNCTION(BlueprintCallable, BlueprintPure, meta=(WorldContext="Caller"))
static ALimenPlayerControllerBase* GetLimenPlayerControllerBase(UObject* Caller, int32 PlayerIndex = 0);
```
* **Specifiers:** `BlueprintCallable, BlueprintPure`, static, world context `Caller`.
* **Parameters:** `Caller` — object used to resolve the world; `PlayerIndex` — zero-based index among `ALimenPlayerControllerBase` actors encountered in a world iterator.
* **Returns:** Matching controller or `nullptr` when no world is resolved or the index is not found.
* **Behavior:** Resolves the world from `Caller` with `ReturnNull` behavior, iterates matching actors, and returns the one at the requested iteration index.

### `ALimenPlayerControllerBase`

```cpp
explicit ALimenPlayerControllerBase(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** `InObjectInitializer` — Unreal initializer forwarded to the superclass.
* **Returns:** None.
* **Behavior:** Enables ticking while paused, sets the input-mode cache to `Undefined`, initializes the pawn-begin-play flag false, and sets yaw and pitch multipliers to `1.f`.

### `PostInitializeComponents`

```cpp
virtual void PostInitializeComponents() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls only `APlayerController::PostInitializeComponents`; this implementation does not perform additional setup here.

### `SetPawn`

```cpp
virtual void SetPawn(APawn* InPawn) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `InPawn` — new pawn, possibly null.
* **Returns:** None.
* **Behavior:** Saves the previous pawn, calls the superclass, unbinds widget delegates, and unbinds pawn delegates from the previous pawn when present. It binds pawn delegates for a non-null new pawn. If the world is not tearing down and the cached Limen HUD is valid, it rebuilds the HUD widgets for the new pawn. Finally, it binds widget delegates when either a new pawn exists or the HUD is valid.

### `ClientSetHUD_Implementation`

```cpp
virtual void ClientSetHUD_Implementation(TSubclassOf<AHUD> NewHUDClass) override;
```
* **Specifiers:** C++ RPC implementation override.
* **Parameters:** `NewHUDClass` — HUD class passed to the superclass.
* **Returns:** None.
* **Behavior:** Calls the superclass implementation, casts `GetHUD()` to `ALimenBaseHUD`, and stores the result in the weak HUD cache. If that HUD is valid and the world is not tearing down, it unbinds widget delegates, refreshes widgets for the current pawn, and binds widget delegates again.

### `OnRep_PlayerState`

```cpp
virtual void OnRep_PlayerState() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the superclass; if the world is not tearing down and the cached Limen HUD is valid, unbinds widget delegates, refreshes widgets for the current pawn, and binds widget delegates again.

### `SetViewTargetWithBlend`

```cpp
virtual void SetViewTargetWithBlend(AActor* NewViewTarget, float BlendTime = 0, EViewTargetBlendFunction BlendFunc = VTBlend_Linear, float BlendExp = 0, bool bLockOutgoing = false) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `NewViewTarget` — requested view target; `BlendTime`, `BlendFunc`, `BlendExp`, `bLockOutgoing` — engine blend settings forwarded to the superclass.
* **Returns:** None.
* **Behavior:** Clears any previous transition timer, calls the superclass with the requested blend arguments, and invokes `BlendViewTargetSet` immediately when `BlendTime` is nearly zero. Otherwise it installs a one-shot timer for the blend duration, capturing the target weakly; the hook runs only if that target is still valid when the timer fires.

### `RequestPause`

```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Controller")
void RequestPause(const EPauseReason Reason);
```
* **Specifiers:** `BlueprintCallable`, category `Limen|Controller`.
* **Parameters:** `Reason` — pause source/context passed to listeners.
* **Returns:** None.
* **Behavior:** Returns without broadcasting if the world is already paused; otherwise broadcasts `OnPauseRequested(this, Reason)`. It does not call `SetPause` itself.

### `RequestUnPause`

```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Controller")
void RequestUnPause();
```
* **Specifiers:** `BlueprintCallable`, category `Limen|Controller`.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Broadcasts `OnUnPauseRequested(this)` only while the world is paused; it does not clear pause itself.

### `ToggleRequestPause`

```cpp
void ToggleRequestPause(const EPauseReason Reason);
```
* **Specifiers:** C++ only.
* **Parameters:** `Reason` — pause reason used only when requesting pause.
* **Returns:** None.
* **Behavior:** Calls `RequestUnPause` if the world is paused; otherwise calls `RequestPause(Reason)`.

### `SetGameInput`

```cpp
UFUNCTION(BlueprintCallable)
virtual void SetGameInput();
```
* **Specifiers:** `BlueprintCallable`, virtual.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Flushes pressed keys, sets `FInputModeGameOnly`, hides the mouse cursor, caches `Game`, and logs the change.

### `SetUIInput`

```cpp
UFUNCTION(BlueprintCallable)
virtual void SetUIInput();
```
* **Specifiers:** `BlueprintCallable`, virtual.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets `FInputModeGameAndUI` with cursor visibility retained during capture, shows the cursor, caches `UI`, and logs the change. It deliberately does not flush pressed keys.

### `SetUIOnlyInput`

```cpp
UFUNCTION(BlueprintCallable)
void SetUIOnlyInput(const bool bShowMouse = true);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `bShowMouse` — whether the mouse cursor is shown; defaults to true.
* **Returns:** None.
* **Behavior:** Flushes pressed keys, sets `FInputModeUIOnly`, sets cursor visibility from the parameter, caches `UIOnly`, and logs the change.

### `SetInputMode` (Limen enum)

```cpp
void SetInputMode(const ELimenInputMode InInputMode);
```
* **Specifiers:** C++ only.
* **Parameters:** `InInputMode` — one of the supported Limen input modes.
* **Returns:** None.
* **Behavior:** Caches the enum then calls the matching game, combined UI/game, or UI-only setter. `Undefined` and other unsupported values trigger `checkNoEntry`.

### `GetInputMode`

```cpp
ELimenInputMode GetInputMode() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Cached Limen input mode.
* **Behavior:** Returns `CurrentInputMode`; calling the engine `FInputModeDataBase` overload directly does not update this cache.

### `SetInputMode` (engine data)

```cpp
virtual void SetInputMode(const FInputModeDataBase& InData) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `InData` — Unreal input-mode configuration.
* **Returns:** None.
* **Behavior:** Forwards directly to `APlayerController::SetInputMode` without updating `CurrentInputMode`.

### `CanSeeLocation`

```cpp
UFUNCTION(BlueprintCallable)
bool CanSeeLocation(const FVector& InLocation) const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `InLocation` — world-space location to test.
* **Returns:** True when the location lies in front of the view direction, is inside the camera manager's field-of-view angle test, and has no visibility-channel obstruction; false otherwise.
* **Behavior:** Normalizes the vector from the player view point, checks its dot product and FOV angle, then performs an `ECC_Visibility` line test while ignoring the controlled pawn.

### `CanSeeActor`

```cpp
UFUNCTION(BlueprintCallable)
bool CanSeeActor(const AActor* OtherActor) const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `OtherActor` — actor whose location and line of sight are tested; invalid or null actors are rejected.
* **Returns:** False for an invalid actor; otherwise true only when the actor is in front, inside the camera manager's FOV test, and `LineOfSightTo` succeeds.
* **Behavior:** Checks `IsValid` first, then applies the view-direction/FOV checks used by `CanSeeLocation` and calls `LineOfSightTo(OtherActor)`.

### `AddYawInput`

```cpp
virtual void AddYawInput(const float Val) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `Val` — input delta multiplied by `MouseYawMultiplier`.
* **Returns:** None.
* **Behavior:** Calls the superclass with the scaled value.

### `AddPitchInput`

```cpp
virtual void AddPitchInput(const float Val) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `Val` — input delta multiplied by `MousePitchMultiplier`.
* **Returns:** None.
* **Behavior:** Calls the superclass with the scaled value.

### `BindPawnDelegates`

```cpp
virtual void BindPawnDelegates(APawn* NewPawn);
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** `NewPawn` — pawn to bind; must be non-null because the implementation uses `check`.
* **Returns:** None.
* **Behavior:** Checks that the pawn is non-null but performs no binding in the base implementation.

### `UnbindPawnDelegates`

```cpp
virtual void UnbindPawnDelegates(APawn* InPawn);
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** `InPawn` — pawn to unbind; must be non-null because the implementation uses `check`.
* **Returns:** None.
* **Behavior:** Checks that the pawn is non-null but performs no unbinding in the base implementation.

### `BindWidgetDelegates`

```cpp
virtual void BindWidgetDelegates();
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty extension hook in the base implementation.

### `UnbindWidgetDelegates`

```cpp
virtual void UnbindWidgetDelegates();
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty extension hook in the base implementation.

### `BlendViewTargetSet`

```cpp
virtual void BlendViewTargetSet(AActor* NewViewTarget);
```
* **Specifiers:** C++ virtual, protected.
* **Parameters:** `NewViewTarget` — target after the requested blend time.
* **Returns:** None.
* **Behavior:** Empty hook invoked immediately for a near-zero blend or later by the blend timer.

### `SetCurrentInputMode`

```cpp
void SetCurrentInputMode(const ELimenInputMode InInputMode);
```
* **Specifiers:** C++ only, protected.
* **Parameters:** `InInputMode` — enum value to store.
* **Returns:** None.
* **Behavior:** Assigns `CurrentInputMode` without applying an Unreal input configuration.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnPauseRequested` (`FPauseRequestDelegate`) | `void(ALimenPlayerControllerBase* Controller, EPauseReason Reason)` | When `RequestPause` runs while `GetWorld()->IsPaused()` is false. |
| `OnUnPauseRequested` (`FLimenPlayerControllerDelegate`) | `void(ALimenPlayerControllerBase* Controller)` | When `RequestUnPause` runs while `GetWorld()->IsPaused()` is true. |

## Lifecycle & Usage Notes

The Limen HUD cache is set in `ClientSetHUD_Implementation`; pawn changes and player-state replication unbind old widget delegates, refresh the HUD, and bind again. `PostInitializeComponents` has no Limen-specific setup. Override the currently empty pawn/widget delegate hooks when bindings are needed. Pause methods only announce requests; a listener must perform the actual pause or unpause. Input mode state is reliable only when using the Limen setters because the engine-data overload bypasses the cached enum. `CanSeeActor` returns false for invalid actors, and visibility tests otherwise depend on a valid player camera manager/world. The yaw and pitch multipliers start at one and this class exposes no public configuration method for them.

## Related
* [Player Control System](limen-game-framework-system-player-control.md)
* [Quick Start: Player Control](limen-game-framework-quickstart-player-control.md)
* [Module Overview](limen-game-framework-overview.md)