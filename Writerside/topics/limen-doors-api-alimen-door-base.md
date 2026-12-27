# ALimenDoorBase

| | |
| :--- | :--- |
| **Module** | `LimenDoors` |
| **Header** | `#include "Doors/LimenDoorBase.h"` |
| **Inherits** | `ALimenInteractable` |
| **Reflection** | `UCLASS(Abstract, Blueprintable, BlueprintType)` |

## Purpose & Role

`ALimenDoorBase` is the abstract interaction and state-machine base for doors. It tracks one `ELimenDoorState`, exposes operations for animated and immediate opening or closing, and provides Blueprint events where a concrete visual implementation supplies its animation or pose changes. Subclass it to connect a door mesh or animation system; the base class does not define a mesh, animation timeline, or lock policy.

Its generic interaction toggles between opening and closing. `ALimenLockDoor` layers handle-specific lock behavior over this base, but the base door's open/close methods themselves do not check lock state.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `bStartOpen` | `bool` | `false` | `EditAnywhere, Category="Limen|Config"` | Selects the settled state applied by `BeginPlay`; it can also be changed at runtime through `SetStartOpen`. |
| `DoorComponentTag` | `FName` | `NAME_None` (default-initialized) | `EditDefaultsOnly, Category="Limen"` | Tag used by immediate open/close operations and `NotifyAnimationFinished` to find the optional primitive component whose navigation relevance follows the settled door pose. At most one matching component is allowed by a runtime `check`. |

## Functions

### `ALimenDoorBase`

```cpp
explicit ALimenDoorBase(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** `InObjectInitializer` — Unreal object initializer passed to the superclass.
* **Returns:** A new door actor.
* **Behavior:** Sets `bStartOpen` to `false` and the internal state to `ELimenDoorState::Undefined`.

### `BeginPlay`

```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override of `AActor::BeginPlay`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass, then applies the configured initial pose without animation by calling `OpenDoorWithoutAnimation` or `CloseDoorWithoutAnimation`. Those operations update the state and broadcast `OnDoorStateChanged` unless the state already equals the requested settled state.

### `SetStartOpen`

```cpp
void SetStartOpen(const bool bNewStartOpen);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen|Doors")`.
* **Parameters:** `bNewStartOpen` — whether BeginPlay should initialize the door open.
* **Returns:** Nothing.
* **Behavior:** Stores the startup choice. It does not immediately change the current pose or state.

### `OpenDoor`

```cpp
virtual void OpenDoor(AController* InController = nullptr, APawn* InPawn = nullptr, const bool bIgnoreRestrictions = true);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen|Doors")`, virtual.
* **Parameters:** `InController`, `InPawn` — interaction context; `bIgnoreRestrictions` — declared option for derived restriction policies.
* **Returns:** Nothing.
* **Behavior:** If already `Open` or `Opening`, returns without an event. Otherwise sets the state to `Opening` and broadcasts `OnDoorStateChanged` before invoking `DoorOpenAnimation`. After the broadcast it checks that the state is still `Opening`; if a listener completed or reversed the transition synchronously, the animation event is skipped. The base implementation does not use the controller, pawn, or `bIgnoreRestrictions`; a derived class must implement any restriction policy.

### `OpenDoorWithoutAnimation`

```cpp
virtual void OpenDoorWithoutAnimation(AController* InController = nullptr, APawn* InPawn = nullptr, const bool bIgnoreRestrictions = true);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen|Doors")`, virtual.
* **Parameters:** `InController`, `InPawn`, and `bIgnoreRestrictions` — same declared context/options as `OpenDoor`; unused by the base implementation.
* **Returns:** Nothing.
* **Behavior:** If not already `Open`, invokes `SetDoorOpenWithoutAnimation`, sets `Open`, updates navigation relevance for the tagged primitive (if any), and broadcasts `OnDoorStateChanged`. It does not run the animated open event. More than one primitive component with the configured tag triggers a runtime `check` failure.

### `CloseDoor`

```cpp
virtual void CloseDoor(AController* InController = nullptr, APawn* InPawn = nullptr);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen|Doors")`, virtual.
* **Parameters:** `InController`, `InPawn` — optional interaction context; unused by the base implementation.
* **Returns:** Nothing.
* **Behavior:** If already `Closed` or `Closing`, returns. Otherwise sets the state to `Closing` and broadcasts `OnDoorStateChanged` before invoking `DoorCloseAnimation`. It invokes the animation only if the state remains `Closing` after the broadcast, allowing a synchronous listener to complete or reverse the transition first.

### `CloseDoorWithoutAnimation`

```cpp
virtual void CloseDoorWithoutAnimation(AController* InController = nullptr, APawn* InPawn = nullptr);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen|Doors")`, virtual.
* **Parameters:** `InController`, `InPawn` — optional context; unused by the base implementation.
* **Returns:** Nothing.
* **Behavior:** If not already `Closed`, invokes `SetDoorCloseWithoutAnimation`, sets `Closed`, updates navigation relevance for the tagged primitive (if any), and broadcasts `OnDoorStateChanged`. It does not run the animated close event. More than one primitive component with the configured tag triggers a runtime `check` failure.

### `IsOpen`

```cpp
bool IsOpen() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Limen|Doors")`.
* **Parameters:** None.
* **Returns:** `true` only when the current state is exactly `ELimenDoorState::Open`; `Opening` is not considered open.
* **Behavior:** Reads the state without changing it.

### `GetDoorState`

```cpp
ELimenDoorState GetDoorState() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The current settled or transitional `ELimenDoorState`.
* **Behavior:** Returns the stored state without side effects.

### `Interact`

```cpp
virtual void Interact(AController* InController, APawn* InPawn) override;
```
* **Specifiers:** C++ override of the inherited interaction hook.
* **Parameters:** `InController`, `InPawn` — forwarded to the requested door operation.
* **Returns:** Nothing.
* **Behavior:** If open or opening, requests close; if closed or closing, requests open. `Undefined` and failure states do not match either branch and therefore do nothing.

### `DoorOpenAnimation` and `DoorCloseAnimation`

```cpp
void DoorOpenAnimation();
void DoorCloseAnimation();
```
* **Specifiers:** `UFUNCTION(BlueprintImplementableEvent, Category = "Limen|Doors")`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Blueprint extension events invoked respectively by `OpenDoor` and `CloseDoor`. The base class supplies no animation implementation.

### `SetDoorOpenWithoutAnimation` and `SetDoorCloseWithoutAnimation`

```cpp
void SetDoorOpenWithoutAnimation();
void SetDoorCloseWithoutAnimation();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Limen|Doors")`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Blueprint extension events invoked by the immediate open and close methods to apply the corresponding pose without an animation. They do not themselves update the C++ state; the calling base method does that after the event returns.

### `ToggleOpenState`

```cpp
void ToggleOpenState();
```
* **Specifiers:** C++ only, protected.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Requests a close when the state is `Open` or `Opening`, or an open when `Closed` or `Closing`. It invokes the door methods without interaction context; other states are unchanged.

### `NotifyAnimationFinished`

```cpp
void NotifyAnimationFinished(const bool bIsOpenAnimation);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`.
* **Parameters:** `bIsOpenAnimation` — `true` when the opening animation completed, `false` when closing completed.
* **Returns:** Nothing.
* **Behavior:** Commits `Open` or `Closed`, finds primitive components carrying `DoorComponentTag`, and uses `check` to assert that no more than one matches. If a match exists, it sets `SetCanEverAffectNavigation` to the same boolean (open enables navigation relevance; closed disables it). With no match, the navigation update is skipped. Finally broadcasts `OnDoorStateChanged`.

### `SetDoorState`

```cpp
void SetDoorState(const ELimenDoorState NewState);
```
* **Specifiers:** C++ only, protected.
* **Parameters:** `NewState` — state to store.
* **Returns:** Nothing.
* **Behavior:** Assigns the internal state without broadcasting `OnDoorStateChanged`.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnDoorStateChanged` | `FOpenStateChangedDelegate(ELimenDoorState DoorState)` | After `OpenDoor`, `OpenDoorWithoutAnimation`, `CloseDoor`, or `CloseDoorWithoutAnimation` changes state; also after `NotifyAnimationFinished`. No broadcast occurs on early-return paths or from `SetDoorState`. |
| `DoorOpenAnimation` | Blueprint event, no parameters | After `OpenDoor` broadcasts `Opening`, if the state is still `Opening`; a synchronous listener that changes state suppresses the event. |
| `DoorCloseAnimation` | Blueprint event, no parameters | After `CloseDoor` broadcasts `Closing`, if the state is still `Closing`; a synchronous listener that changes state suppresses the event. |
| `SetDoorOpenWithoutAnimation` | Blueprint event, no parameters | When `OpenDoorWithoutAnimation` proceeds past its already-open guard. |
| `SetDoorCloseWithoutAnimation` | Blueprint event, no parameters | When `CloseDoorWithoutAnimation` proceeds past its already-closed guard. |

## Lifecycle & Usage Notes

The actor begins in `Undefined`; `BeginPlay` establishes its initial state and visual pose. A Blueprint subclass should implement the pose/animation events and call `NotifyAnimationFinished(true)` or `NotifyAnimationFinished(false)` when the corresponding animation completes, otherwise an animated request remains in `Opening` or `Closing`. Animated transition state is broadcast before the Blueprint animation event, and a synchronous listener can change state and suppress that event. Immediate operations and animation completion update navigation relevance before broadcasting the settled state. `DoorComponentTag` must identify zero or one primitive component; multiple matches trigger a check failure. Door state and interaction code run through the actor's normal game-thread lifecycle; no replication behavior is implemented here.

## Related
* [Door State System](limen-doors-system-door-state.md)
* [Door State Quick Start](limen-doors-quickstart-door-state.md)
* [`ELimenDoorState` API](limen-doors-api-e-limen-door-state.md)