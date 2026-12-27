# ULimenDamageComponent

 | |
 :--- | :--- |
 **Module** | `LimenWeapons` |
 **Header** | `#include "Components/LimenDamageComponent.h"` |
 **Inherits** | `UActorComponent` |
 **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

`ULimenDamageComponent` is an actor-side damage receiver. Call `ApplyDamage` to enqueue an application; on each valid authority-side component tick, it asks the selected damage type to process the amount, applies an optional custom calculation function, and reliably multicasts a processed `OnDamageReceived` event. This keeps weapon and damageable-actor coupling low: a fire method only needs to find this component on a hit actor.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnDamageReceived` | `FLimenDamageEvent` | Unbound delegate | `BlueprintAssignable` | Broadcast with the weakly resolved instigator/causer, damage type class, and processed `FDamageInfo` for each processed tick. |

## Functions

### `ULimenDamageComponent`
```cpp
ULimenDamageComponent();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** No value.
* **Behavior:** Enables component replication, enables ticking, disables any-thread ticking, and activates the component by default.

### `EndPlay`
```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `EndPlayReason` — Unreal's reason for ending play.
* **Returns:** No value.
* **Behavior:** Marks the component as ending, calls the parent implementation, and clears queued applications and strong references to damage-type instances.

### `TickComponent`
```cpp
virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
```
* **Specifiers:** C++ override.
* **Parameters:** `DeltaTime` — elapsed tick time; `TickType` and `ThisTickFunction` — standard component tick context.
* **Returns:** No value.
* **Behavior:** After the parent tick, returns without processing if ending, ownerless, not authoritative, or given a non-finite/negative delta. It moves the queued applications to a local batch so callbacks can enqueue new damage safely. For each item it runs `ProcessRawDamage` when the type instance is valid (otherwise uses the supplied raw amount), then applies the optional calculation callback. It queues applications whose type says to continue, removes completed type instances, and multicasts each processed payload.

### `ApplyDamage` (copying overload)
```cpp
virtual void ApplyDamage(AController* Instigator, AActor* Causer, const TSubclassOf<ULimenDamageType>& DamageType, const FDamageParameters& DamageParams);
```
* **Specifiers:** C++ virtual method.
* **Parameters:** `Instigator` — credited controller, may be null; `Causer` — direct causing actor, may be null; `DamageType` — optional concrete damage type class; `DamageParams` — finite raw damage and hit context, copied into the queue.
* **Returns:** No value.
* **Behavior:** Does nothing while ending, without a valid authoritative owner, for non-finite `DamageValue`, or when the supplied class is abstract. Otherwise creates a type object when a class was supplied and queues the source and copied parameters. A null class is accepted and uses the raw damage value for one tick.

### `ApplyDamage` (moving overload)
```cpp
virtual void ApplyDamage(AController* Instigator, AActor* Causer, const TSubclassOf<ULimenDamageType>& DamageType, FDamageParameters&& DamageParams);
```
* **Specifiers:** C++ virtual method.
* **Parameters:** Same source and type parameters as the copying overload; `DamageParams` is an rvalue whose contents are moved into the queued application after validation.
* **Returns:** No value.
* **Behavior:** Applies the same authority, ending-state, finite-value, and non-abstract-class checks as the copying overload, then constructs and queues the application using `MoveTempIfPossible` on the payload.

### `SetDamageCalculationFunction` (object method)
```cpp
template<typename T>
void SetDamageCalculationFunction(T* Object, TMemFunPtrType<true, T, float(const FDamageParameters&, const ULimenDamageType*)>::Type Callback);
```
* **Specifiers:** C++ function template.
* **Parameters:** `Object` — object whose method calculates final tick damage; `Callback` — const member function receiving processed parameters and the damage type.
* **Returns:** No value.
* **Behavior:** Stores an adapter invoked after damage-type processing. If `T` derives from `UObject`, it captures the object weakly; if that object has expired, the input `DamageValue` is returned. For non-`UObject` types it captures the raw pointer and calls it when non-null, otherwise falls back to `DamageValue`.

### `SetDamageCalculationFunction` (callable overload)
```cpp
void SetDamageCalculationFunction(const TFunction<float(const FDamageParameters&, const ULimenDamageType*)>& InFunction);
```
* **Specifiers:** C++ method.
* **Parameters:** `InFunction` — callable receiving the type-processed `FDamageParameters` and damage type.
* **Returns:** No value.
* **Behavior:** Copies the callable into the component's calculation slot. Passing an empty function clears the custom calculation; subsequent ticks use the damage type's returned amount directly.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnDamageReceived` (`FLimenDamageEvent`) | `(AController* Instigator, AActor* Causer, TSubclassOf<ULimenDamageType> DamageType, const FDamageInfo& Damage)` | The reliable multicast implementation broadcasts after each valid authority-side tick has processed an application. It fires once per application tick, including the final tick, and sends the processed damage value in `Damage`. |

## Lifecycle & Usage Notes

The component processes damage only on its owner's authority and performs work on the game thread. The multicast RPC relays the event to clients; it does not apply engine health changes itself. UObject callback targets are weakly held, while a non-UObject callback's captured raw pointer remains the caller's lifetime responsibility. Reentrant applications are placed into the next tick batch because the active array is moved before callbacks run.

## Related
* [`FDamageInfo` API Reference](limen-weapons-api-f-damage-info.md)
* [`FDamageParameters` API Reference](limen-weapons-api-f-damage-parameters.md)
* [`ULimenDamageType` API Reference](limen-weapons-api-u-limen-damage-type.md)
* [Damage](limen-weapons-system-damage.md)
* [Receive damage](limen-weapons-quickstart-damage.md)