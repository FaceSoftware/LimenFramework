# ULimenHoldComponent

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Components/LimenHoldComponent.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenHoldComponent` stores one currently held actor and replicates the current/previous references. It offers typed and interface-oriented C++ accessors, plus an old/new notification for presentation or gameplay code. It does not attach, pick up, drop or validate the actor; callers remain responsible for those behaviors.

## Properties

The component's replicated `WeaponData` is private; its fields are documented in [FLimenItemHoldComponent_ReplicatedData](limen-interaction-api-flimen-item-hold-component-replicated-data.md). The public event is documented under **Delegates & Events**.

## Functions

### `ULimenHoldComponent`
```cpp
ULimenHoldComponent();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** A replicated hold component.
* **Behavior:** Enables replication by default.

### `GetLifetimeReplicatedProps`
```cpp
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
```
* **Specifiers:** Override
* **Parameters:** `OutLifetimeProps` — Unreal replication-property output.
* **Returns:** Nothing.
* **Behavior:** Registers `WeaponData` for replication with rep-notify and push-model parameters.

### `Hold` / `StopHolding`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Interaction")
void Hold(AActor* InActor);
UFUNCTION(BlueprintCallable, Category="Limen|Interaction")
void StopHolding();
```
* **Specifiers:** BlueprintCallable
* **Parameters:** `InActor` — Actor to hold; null is ignored.
* **Returns:** Nothing.
* **Behavior:** `Hold` routes through `NETWORK_PREDICTION` to update locally and dispatch the server RPC as appropriate. `StopHolding` uses the corresponding predicted/server stop flow. Holding the same actor again produces no change event; stopping always stores the former current actor as `Previous`, clears `Current`, marks authority state dirty and broadcasts.

### `IsHoldingSomething`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Interaction")
bool IsHoldingSomething() const;
template<typename T> bool IsHoldingSomething() const;
```
* **Specifiers:** The non-template method is BlueprintCallable; the template is C++ only.
* **Parameters:** `T` — Optional actor class checked by the template.
* **Returns:** True when a current actor exists; the template additionally requires that it casts to `T`.
* **Behavior:** The template first checks the untyped state, then delegates to `GetActor<T>()`.

### `GetActor`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Interaction")
AActor* GetActor() const;
template<typename T> T* GetActor() const;
template<typename T> T* GetActorChecked() const;
```
* **Specifiers:** The non-template method is BlueprintCallable; templates are C++ only.
* **Parameters:** `T` — Must derive from `AActor`.
* **Returns:** The current actor, a cast pointer or, for the checked template, an asserted cast result.
* **Behavior:** The typed accessor returns null on cast mismatch. `GetActorChecked<T>` uses `CastChecked` and asserts on an incompatible or null actor.

### `GetInterface`
```cpp
template<typename I> TScriptInterface<I> GetInterface() const;
```
* **Specifiers:** C++ template only
* **Parameters:** `I` — Actual interface type, not its `UInterface` reflection wrapper.
* **Returns:** `TScriptInterface<I>` constructed from the held actor; empty if it does not implement the interface.
* **Behavior:** A compile-time assertion rejects a UObject-derived `UInterface` wrapper type.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnItemChanged` | `FActorChanged(AActor* Old, AActor* New)` | When local hold state changes, or on rep-notify when the replicated current actor differs from its old value. Calling `StopHolding` while already empty still broadcasts null/null locally. |

## Lifecycle & Usage Notes

`WeaponData` is replicated to all clients. Authority-side state is marked dirty; `NETWORK_PREDICTION` also provides the owning-client interaction path. The component accepts any non-null actor and does not check `ILimenHoldableItem` or update actor attachment/visibility. Use the interface or gameplay code separately when such policy is needed.

## Related
* [Item Holding](limen-interaction-system-item-holding.md)
* [Item Holding Quick Start](limen-interaction-quickstart-item-holding.md)
* [FLimenItemHoldComponent_ReplicatedData](limen-interaction-api-flimen-item-hold-component-replicated-data.md)
* [ILimenHoldableItem](limen-interaction-api-ilimen-holdable-item.md)