# ULimenLock

| | |
| :--- | :--- |
| **Module** | `LimenDoors` |
| **Header** | `#include "Components/LimenLock.h"` |
| **Inherits** | `UActorComponent` |
| **Reflection** | `UCLASS(BlueprintType, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenLock` is an actor component that stores a lock keyword and an active lock state. It validates a presented `FName` before changing state and emits a lock or unlock delegate only when a successful change is applied. `ALimenLockDoor` uses separate instances for its inside and outside handles; the component does not itself find keys, handle input, or enforce door opening restrictions.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Keyword` | `FName` | `NAME_None` (default-initialized) | `EditAnywhere, BlueprintReadOnly, Category="Limen"` | Keyword that `TryKeyword` accepts. It can be changed through `SetKeyword`. |
| `bStartLocked` | `bool` | `false` | `EditAnywhere, Category="Limen"` | Initial state applied by `BeginPlay` only if the component is active. `SetStartLocked` changes this startup setting. |
| `bIsLocked` | `bool` | `false` initially | No reflection specifier; private | Stored state. `IsLocked` returns `false` when the component is inactive even if this stored value is true. |

## Functions

### `ULimenLock`

```cpp
explicit ULimenLock(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** `ObjectInitializer` — Unreal object initializer.
* **Returns:** A new lock component.
* **Behavior:** Enables auto-activation and initializes both startup and stored lock state to unlocked.

### `BeginPlay`

```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override of `UActorComponent::BeginPlay`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass, then sets the stored state to `bStartLocked && IsActive()`. It does not broadcast `OnLocked` or `OnUnlocked` during initialization.

### `SetStartLocked`

```cpp
void SetStartLocked(const bool bNewLocked);
```
* **Specifiers:** C++ only.
* **Parameters:** `bNewLocked` — desired lock state when BeginPlay applies the initial state.
* **Returns:** Nothing.
* **Behavior:** Updates `bStartLocked`; it does not immediately change `bIsLocked` or broadcast an event.

### `SetKeyword`

```cpp
void SetKeyword(const FName& NewKeyword);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`.
* **Parameters:** `NewKeyword` — the exact name a lock operation must present.
* **Returns:** Nothing.
* **Behavior:** Replaces `Keyword` without changing the state.

### `GetKeyword`

```cpp
FName GetKeyword() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`.
* **Parameters:** None.
* **Returns:** The configured lock keyword.
* **Behavior:** Returns the stored name without side effects.

### `IsLocked`

```cpp
virtual bool IsLocked() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`, virtual.
* **Parameters:** None.
* **Returns:** `false` while the component is inactive; otherwise the stored state.
* **Behavior:** Checks component activity before returning `bIsLocked`.

### `SetLockedState`

```cpp
virtual void SetLockedState(const bool bLocked);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`, virtual.
* **Parameters:** `bLocked` — state to store.
* **Returns:** Nothing.
* **Behavior:** Directly assigns `bIsLocked`, irrespective of activation, and never broadcasts either transition delegate.

### `ChangeLockedState` (single keyword)

```cpp
bool ChangeLockedState(AController* Controller, APawn* Pawn, FName Test, const bool bLock);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`.
* **Parameters:** `Controller`, `Pawn` — context passed to the transition delegate; `Test` — candidate keyword; `bLock` — requested state.
* **Returns:** `true` if the request is already satisfied or a matching keyword successfully changes the state; otherwise `false`.
* **Behavior:** First returns `true` if the requested state equals the stored `bIsLocked`, without checking activity or keyword and without broadcasting. Otherwise it rejects inactive components and nonmatching keywords. On success it stores the requested state and broadcasts `OnLocked` when locking or `OnUnlocked` when unlocking, passing controller and pawn.

### `ChangeLockedState` (keyword candidates)

```cpp
bool ChangeLockedState(AController* Controller, APawn* Pawn, const TArray<const FName>& Test, const bool bLock);
```
* **Specifiers:** C++ only.
* **Parameters:** `Controller`, `Pawn` — transition context; `Test` — candidate keywords tried in iteration order; `bLock` — requested state.
* **Returns:** `true` as soon as a candidate is accepted by the single-key overload; otherwise `false`, including an empty array.
* **Behavior:** Tries candidates sequentially and stops at the first successful result. Because the single-key overload treats an already-satisfied state as success, that no-op result also ends iteration.

### `TryKeyword`

```cpp
bool TryKeyword(const FName& Test) const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`.
* **Parameters:** `Test` — candidate name.
* **Returns:** Whether `Test` is exactly equal to `Keyword`.
* **Behavior:** Performs name equality only; component activity and lock state are not checked.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnLocked` | `FLimenLockEvent(AController* Controller, APawn* Pawn)` | After `ChangeLockedState` changes the stored state from unlocked to locked following activity and keyword checks. |
| `OnUnlocked` | `FLimenLockEvent(AController* Controller, APawn* Pawn)` | After `ChangeLockedState` changes the stored state from locked to unlocked following activity and keyword checks. |

The multicast delegate type is declared in the class; the event members are native C++ delegates, not reflected Blueprint-assignable properties. Direct assignment, initialization, already-satisfied requests, and failed checks do not broadcast.

## Lifecycle & Usage Notes

The component is constructed active and unlocked. `BeginPlay` applies `bStartLocked` only when active; an inactive lock is also reported as unlocked by `IsLocked`. `SetLockedState` is a deliberate event-free state assignment, unlike a successful `ChangeLockedState`. The component and its delegates have no replication behavior implemented in this class.

## Related
* [Locks and Keys System](limen-doors-system-locks-and-keys.md)
* [Locks and Keys Quick Start](limen-doors-quickstart-locks-and-keys.md)
* [`ALimenLockDoor` API](limen-doors-api-alimen-lock-door.md)