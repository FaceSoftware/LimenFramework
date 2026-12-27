# Damage

| | |
| :--- | :--- |
| **Module** | `LimenWeapons` |
| **Entry Point** | `ULimenDamageComponent` |
| **Dependencies** | `Core`, `CoreUObject`, `Engine` |

## Overview & Problem Solved

This system delivers damage to an actor. A source queues a damage application on the target's `ULimenDamageComponent`. The component processes it on its next tick, through a damage type object and an optional target-specific calculation, and broadcasts the result.

It does not track health, kill actors, or use the engine's `TakeDamage` pipeline. You subtract health in an `OnDamageReceived` handler. It also does not depend on weapons: traps, fire, or falls can use it.

## Architecture & Key Components

| Type | Role |
| :--- | :--- |
| [`ULimenDamageComponent`](limen-weapons-api-u-limen-damage-component.md) | Blueprint-spawnable, replicated, ticking component on the target. |
| [`ULimenDamageType`](limen-weapons-api-u-limen-damage-type.md) | Policy object created per application. Computes each tick's damage and says when to stop. |
| [`FDamageParameters`](limen-weapons-api-f-damage-parameters.md) | Value and hit context supplied by the source. |
| [`FDamageInfo`](limen-weapons-api-f-damage-info.md) | Queued application: source, type class, parameters, and the runtime type instance. |

### Data

| `FDamageParameters` field | Default | Description |
| :--- | :--- | :--- |
| `DamageValue` | `0` | Raw value before processing. Must be finite. |
| `HitComponent` | Null | Struck component, weak. |
| `HitBoneName` | None | Struck bone. |
| `DamageDirection` | Zero | Direction, as defined by the source. The built-in hitscan passes impact-to-shooter. |

| `FDamageInfo` field | Description |
| :--- | :--- |
| `Instigator` | Weak controller credited with the damage. |
| `Causer` | Weak actor that caused it. |
| `DamageTypeClass` | Class used for the application. |
| `DamageParameters` | In notifications, `DamageValue` holds the **processed** value. |
| `DamageType` | Weak runtime instance. Not a `UPROPERTY`, so it is C++ only and does not replicate. |

## Lifecycle & Data Flow

### Initialization

The constructor enables replication, game thread ticking, and auto activation.

### Applying damage

`ApplyDamage(Instigator, Causer, DamageType, Parameters)` has copy and move overloads. Both ignore the call, without a log, when:

* the component is ending play;
* it has no owner, or the owner lacks authority;
* `DamageValue` is not finite;
* the damage type class is abstract.

Otherwise they create a damage type instance outered to the component, keep a strong reference to it, and queue the application. A null class is allowed and gives a one-shot application of the raw value.

Nothing happens synchronously. Delivery is on the component's next tick.

### Tick

On the authority, for a finite, non-negative `DeltaTime`:

1. The queue is moved aside, so damage applied from any callback waits for the next tick.
2. For each application:
   * `ProcessRawDamage(DeltaTime, OriginalParameters)` computes this tick's value (or the raw value without a type).
   * The calculation callback, if set, adjusts it.
   * `ShouldStopApplyingDamage()` decides whether the application is dropped or queued again.
3. Each processed result is sent with a reliable multicast, which broadcasts `OnDamageReceived`.

All calculations for a tick run before the first broadcast. The original parameters are kept, so processing does not compound between ticks.

### Delegates

| Delegate | Signature | When it fires |
| :--- | :--- | :--- |
| `OnDamageReceived` | `FLimenDamageEvent(AController* Instigator, AActor* Causer, TSubclassOf<ULimenDamageType> DamageType, const FDamageInfo& Damage)` | Once per application per processed tick, on the server and on clients that receive the multicast. |

### Damage types

The base `ULimenDamageType` returns the raw value and stops after one tick. Subclasses override:

| Function | Purpose |
| :--- | :--- |
| `float ProcessRawDamage(const float DeltaSeconds, const FDamageParameters&)` | Value for this interval. May update instance state. |
| `bool ShouldStopApplyingDamage() const` | Called after processing. Return `false` to run again next tick. |

Because every application has its own instance, timers and counters can be plain members.

### Teardown

`EndPlay` sets a permanent ending flag, empties the queue, and releases the damage type instances. Processing and broadcasting stop at once, even if `EndPlay` happens inside a callback. The component does not accept damage again afterwards.

## Decoupling & Extension Points

| Extension point | Kind | Use it to |
| :--- | :--- | :--- |
| `ULimenDamageType` subclass | C++ | Damage over time, ramping, or delayed damage. |
| `SetDamageCalculationFunction(Object, &Class::Method)` | C++ template | Target-specific rules such as armor. The method must be `const`. |
| `SetDamageCalculationFunction(TFunction)` | C++ | The same with a lambda. An empty function restores the default. |
| `OnDamageReceived` | Dynamic multicast | Health, reactions, UI. |
| `ApplyDamage` | C++ `virtual` | Filter or modify incoming damage. |

A method bound on a `UObject` is held weakly: once the object is collected, or if it was null, the type-processed value passes through. A non-`UObject` object is held by raw pointer, so it must outlive the component. A lambda's captures are your responsibility.

The callback receives a copy of the parameters in which `DamageValue` already holds the value **after** damage type processing. There is one calculation callback per component; setting it replaces the previous one.

`ApplyDamage` and `SetDamageCalculationFunction` are not exposed to Blueprint. Blueprints can bind `OnDamageReceived`.

## Limitations & Edge Cases

* **Authority only.** Calls on clients are ignored. The owner actor must replicate for clients to receive notifications.
* **Handlers run everywhere.** Guard gameplay changes with `HasAuthority()`.
* **Replicated payload is partial.** `DamageType` is null on clients. An instigating controller is only resolvable on its own client, and causer or component references are null where those objects are not network addressable.
* **Reliable multicast every tick.** Persistent damage sends one reliable RPC per application per tick. Many long effects can saturate the reliable buffer.
* **Frame-based delivery.** A persistent type that returns a value without scaling by `DeltaSeconds` deals frame-rate dependent damage.
* **No removal API.** A persistent application ends only when its type says so or the component ends play.
* **No ticking, no delivery.** Deactivating the component leaves damage queued.

## Related

* [Quick Start: Damage](limen-weapons-quickstart-damage.md)
* [Fire Methods](limen-weapons-system-fire-methods.md)
* [Module Overview](limen-weapons-overview.md)
