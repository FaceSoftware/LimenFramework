# ALimenLockDoor

| | |
| :--- | :--- |
| **Module** | `LimenDoors` |
| **Header** | `#include "Doors/LimenLockDoor.h"` |
| **Inherits** | `ALimenDoorBase` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenLockDoor` adds independent inside and outside handle locks to `ALimenDoorBase`. It discovers interaction components by component tag at BeginPlay, binds each discovered handle to the corresponding interaction callback, and asks a subclass to resolve a player's key for a particular lock. A successful key match unlocks the selected lock and directly releases the opposite lock.

The handle callbacks perform the key lookup and unlocking workflow. Generic actor interaction is intentionally disabled. The `OpenDoor` overrides can optionally refuse opening when either lock is engaged (`bIgnoreRestrictions = false`); by default that restriction is ignored, and closing is not gated.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `DoorUnlockFailedNotification` | `FNotificationParams` | Display time `3.f`, title `Door`, message `Door locked` | `EditAnywhere, Category="Limen|Notifications"` | Parameters used when a lock attempt is reported as unsuccessful, if the controller has the required player HUD notification component. |
| `DoorUnlockSuccessNotification` | `FNotificationParams` | Display time `3.f`, title `Door`, message `Door unlocked` | `EditAnywhere, Category="Limen|Notifications"` | Parameters used when an attempt leaves neither lock engaged and the player HUD notification component is available. |
| `InsideLock` | `TObjectPtr<ULimenLock>` | Created default subobject named `InsideLock`, auto-activated | `EditDefaultsOnly, BlueprintReadOnly` | Lock associated with the inside handle. |
| `OutsideLock` | `TObjectPtr<ULimenLock>` | Created default subobject named `OutsideLock`, auto-activated | `EditDefaultsOnly, BlueprintReadOnly` | Lock associated with the outside handle. |
| `InsideHandleInteraction` | `TWeakObjectPtr<ULimenInteractableComponent>` | Empty until found at BeginPlay | No reflection specifier; protected | Weak reference to the last encountered interactable component tagged with `InsideHandleInteractionTag`; its `OnInteract` delegate is bound to the inside callback. |
| `OutsideHandleInteraction` | `TWeakObjectPtr<ULimenInteractableComponent>` | Empty until found at BeginPlay | No reflection specifier; protected | Weak reference to the last encountered interactable component tagged with `OutsideHandleInteractionTag`; its `OnInteract` delegate is bound to the outside callback. |
| `InsideHandleInteractionTag` | `FName` | `in` | `EditDefaultsOnly, BlueprintReadOnly, Category="Limen|Config"` | Component tag used to discover the inside interaction component. |
| `OutsideHandleInteractionTag` | `FName` | `out` | `EditDefaultsOnly, BlueprintReadOnly, Category="Limen|Config"` | Component tag used to discover the outside interaction component. |

## Functions

### `ALimenLockDoor`

```cpp
explicit ALimenLockDoor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** `ObjectInitializer` — Unreal object initializer passed to the base actor.
* **Returns:** A new lock door actor.
* **Behavior:** Creates and auto-activates the two lock subobjects, sets default success/failure notification values, and sets handle tags to `in` and `out`.

### `BeginPlay`

```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override of the inherited actor lifecycle hook.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls `ALimenDoorBase::BeginPlay`, then scans `GetInteractableComponents()`. Components carrying the inside tag are bound to `InteractInsideHandle`; otherwise components carrying the outside tag are bound to `InteractOutsideHandle`. The loop stores the last matching component for each tag and does not report missing or duplicate tags.

### `OpenDoor`

```cpp
virtual void OpenDoor(AController* InController = nullptr, APawn* InPawn = nullptr, const bool bIgnoreRestrictions = true) override;
```
* **Specifiers:** C++ virtual override of the `ALimenDoorBase` operation.
* **Parameters:** `InController`, `InPawn` — interaction context forwarded to the base operation; `bIgnoreRestrictions` — when `false`, the door refuses to open if either lock currently reports locked.
* **Returns:** Nothing.
* **Behavior:** Returns without changing door state when restrictions are enabled and `IsAnyHandleLocked()` is true. Otherwise delegates to `ALimenDoorBase::OpenDoor`, which handles transition state, broadcasts, and animation dispatch. The default `true` value bypasses the lock check.

### `OpenDoorWithoutAnimation`

```cpp
virtual void OpenDoorWithoutAnimation(AController* InController = nullptr, APawn* InPawn = nullptr, const bool bIgnoreRestrictions = true) override;
```
* **Specifiers:** C++ virtual override of the `ALimenDoorBase` operation.
* **Parameters:** `InController`, `InPawn` — interaction context forwarded to the base operation; `bIgnoreRestrictions` — when `false`, the door refuses to open if either lock currently reports locked.
* **Returns:** Nothing.
* **Behavior:** Returns without changing door state when restrictions are enabled and `IsAnyHandleLocked()` is true. Otherwise delegates to the base immediate-open operation, which applies the open pose, commits the open state, updates navigation relevance, and broadcasts the state change. The default `true` value bypasses the lock check.

### `GetInsideLock`

```cpp
ULimenLock* GetInsideLock() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The inside lock subobject pointer.
* **Behavior:** Returns `InsideLock.Get()`.

### `GetOutsideLock`

```cpp
ULimenLock* GetOutsideLock() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** The outside lock subobject pointer.
* **Behavior:** Returns `OutsideLock.Get()`.

### `IsAnyHandleLocked`

```cpp
bool IsAnyHandleLocked() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`.
* **Parameters:** None.
* **Returns:** `true` when either lock's `IsLocked()` returns true.
* **Behavior:** Queries both lock components with short-circuit OR. Inactive locks report unlocked through `ULimenLock::IsLocked`.

### `Interact`

```cpp
virtual void Interact(AController* InController, APawn* InPawn) override;
```
* **Specifiers:** C++ override, protected.
* **Parameters:** `InController`, `InPawn` — generic interaction context, intentionally unused.
* **Returns:** Nothing.
* **Behavior:** Empty override; generic interaction on the actor does not toggle the door. The tagged handle callbacks are the intended interaction path.

### `InteractInsideHandle`

```cpp
virtual void InteractInsideHandle(AController* InController, APawn* InPawn);
```
* **Specifiers:** C++ only, protected virtual.
* **Parameters:** `InController`, `InPawn` — context passed to door operations and key lookup.
* **Returns:** Nothing.
* **Behavior:** If the inside lock is not locked, first delegates to the base door interaction (toggle). If either lock remains locked, attempts to unlock from inside and then calls `OnDoorTryUnlock` with success equal to `!IsAnyHandleLocked()`. If both locks are already unlocked, no unlock notification is attempted.

### `InteractOutsideHandle`

```cpp
virtual void InteractOutsideHandle(AController* InController, APawn* InPawn);
```
* **Specifiers:** C++ only, protected virtual.
* **Parameters:** `InController`, `InPawn` — context passed to door operations and key lookup.
* **Returns:** Nothing.
* **Behavior:** If the outside lock is not locked, delegates to the base door interaction and returns. Otherwise, when either lock is locked, attempts to unlock from outside and reports success according to whether either lock remains engaged.

### `GetKeyFromPlayer`

```cpp
virtual ALimenKey* GetKeyFromPlayer(ULimenLock* LockContext, AController* InController, APawn* InPawn) const;
```
* **Specifiers:** C++ only, protected virtual hook.
* **Parameters:** `LockContext` — lock being operated; `InController`, `InPawn` — player interaction context.
* **Returns:** `nullptr` in the base implementation; a subclass can return a key actor for comparison against the lock keyword.
* **Behavior:** The base implementation always returns `nullptr` and does not inspect the player. A subclass can override this hook to implement inventory or possession lookup; the returned key's `GetKeyword()` is used by the handle-unlock flow.

### `OnDoorTryUnlock`

```cpp
virtual void OnDoorTryUnlock(AController* InController, APawn* InPawn, bool bSuccess);
```
* **Specifiers:** C++ only, protected virtual.
* **Parameters:** `InController` — used to locate a player controller/HUD; `InPawn` — interaction context (unused by this implementation); `bSuccess` — chooses the configured success or failure notification.
* **Returns:** Nothing.
* **Behavior:** Returns without action unless the controller is an `APlayerController` with a HUD containing `ULimenNotificationComponent`. Otherwise creates a notification from the selected params and queues it on that component.

### `UnlockAllLocks`

```cpp
void UnlockAllLocks(ALimenKey* Key, AController* InController, APawn* InPawn) const;
```
* **Specifiers:** C++ only, protected.
* **Parameters:** `Key` — key candidate; `InController`, `InPawn` — intended transition context.
* **Returns:** Nothing.
* **Behavior:** Returns immediately for an invalid key. If the inside lock is locked and accepts the key keyword, it unlocks that lock through `ChangeLockedState` and directly sets the outside lock unlocked. Otherwise, if the outside lock is locked and accepts the keyword, it unlocks that lock and directly sets the inside lock unlocked. The opposite lock's direct state assignment does not broadcast its lock delegate; the selected lock may broadcast `OnUnlocked` through `ChangeLockedState`. If neither lock accepts the keyword, no state changes.

### `UnlockFromInside` and `UnlockFromOutside`

```cpp
void UnlockFromInside(AController* InController, APawn* InPawn);
void UnlockFromOutside(AController* InController, APawn* InPawn);
```
* **Specifiers:** C++ only, private.
* **Parameters:** `InController`, `InPawn` — passed to key lookup and lock transition delegates.
* **Returns:** Nothing.
* **Behavior:** Each resolves a key for its associated lock. If the key is valid and its keyword successfully unlocks that lock, the helper directly sets the opposite lock unlocked using `SetLockedState`; this direct assignment emits no opposite-lock event. The matching lock's `ChangeLockedState` can broadcast its unlock event.

## Lifecycle & Usage Notes

Configure interaction components with tags matching `in` and `out` (or the overridden tag properties) before BeginPlay, and override `GetKeyFromPlayer` in a concrete subclass if player key lookup is needed; the default returns `nullptr`. Missing tagged components simply leave their weak references unbound. The lock state gates handle callbacks and calls to `OpenDoor`/`OpenDoorWithoutAnimation` only when `bIgnoreRestrictions` is `false`; its default is `true`, and closing is not gated by these overrides. `UnlockAllLocks` is a protected helper, but the current handle callbacks use their side-specific unlock helpers instead.

## Related
* [Locks and Keys System](limen-doors-system-locks-and-keys.md)
* [Locks and Keys Quick Start](limen-doors-quickstart-locks-and-keys.md)
* [`ALimenDoorBase` API](limen-doors-api-alimen-door-base.md)
* [`ULimenLock` API](limen-doors-api-ulimen-lock.md)
* [`ALimenKey` API](limen-doors-api-alimen-key.md)