# ALimenGameplayActor

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Actors/LimenGameplayActor.h"` |
| **Inherits** | `AActor` |
| **Reflection** | `UCLASS(Abstract, Blueprintable, BlueprintType)` |

## Purpose & Role

`ALimenGameplayActor` is an abstract base for replicated actors that need to be removed from active gameplay without destroying their world instance. Its gameplay state controls visibility and collision; it does not destroy the actor or automatically disable its tick, components, or gameplay logic. Derive from it for actors that must be hidden/disabled and later restored, and use [`ELimenGameplayActorState`](limen-core-api-limen-gameplay-actor-state.md) to inspect state.

## Properties

The replicated `GameplayState` is private and is intentionally changed through the public methods. There are no public or protected properties.

## Functions

### `ALimenGameplayActor`
```cpp
explicit ALimenGameplayActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** `ObjectInitializer` — Unreal object initializer.
* **Returns:** None.
* **Behavior:** Enables actor ticking, initializes state to `Undefined`, and enables replication and always-relevant replication.

### `GetLifetimeReplicatedProps`
```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** C++ override.
* **Parameters:** `OutLifetimeProps` — Unreal lifetime-property list.
* **Returns:** None.
* **Behavior:** Calls the base implementation and registers `GameplayState` with `OnRep_GameplayState` using push-based replication and `COND_None`.

### `RemoveFromGameplay`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Gameplay Actor")
void RemoveFromGameplay();
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Runs local removal under the replication-prediction helper and sends the reliable server RPC when the caller is a client. Repeated removal has no effect.

### `AddToGameplay`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Gameplay Actor")
void AddToGameplay(const bool bEnableCollision = true);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** `bEnableCollision` — Selects active-with-collision or active-without-collision.
* **Returns:** None.
* **Behavior:** Applies the matching active state locally under network prediction and requests the same state on the server. An already matching state is left unchanged.

### `IsRemovedFromGameplay`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Gameplay Actor")
bool IsRemovedFromGameplay() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Whether the stored state equals `OutOfGameplay`.
* **Behavior:** Reads the state without changing actor behavior.

### `GetGameplayState`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Gameplay Actor")
ELimenGameplayActorState GetGameplayState() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** The current replicated gameplay state.
* **Behavior:** Returns the state as stored locally.

### `GameplayStateChanged`
```cpp
virtual void GameplayStateChanged();
```
* **Specifiers:** Protected C++ virtual extension point.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Active states unhide the actor and select collision on/off; `OutOfGameplay` hides it and disables collision; `Undefined` makes no change. It runs after local changes and from RepNotify. Override to add state reactions and preserve base behavior when needed.

## Lifecycle & Usage Notes

`GameplayState` is registered for RepNotify. Removal/addition update it immediately on the client through prediction and also route to the server; clients apply server updates in `OnRep_GameplayState`. These operations do not destroy the actor or turn off tick. The base class sets `bAlwaysRelevant` and enables actor ticking.

## Related
* [Gameplay Actor State](limen-core-api-limen-gameplay-actor-state.md)
* [Gameplay Framework](limen-core-system-gameplay-framework.md)
* [Quick Start](limen-core-quickstart-gameplay-framework.md)