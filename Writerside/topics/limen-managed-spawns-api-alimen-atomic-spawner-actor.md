# ALimenAtomicSpawnerActor

 | |
 :--- | :--- |
 **Module** | `LimenManagedSpawns` |
 **Header** | `#include "Components/LimenAtomicSpawner.h"` |
 **Inherits** | `ALimenGameplayActor` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenAtomicSpawnerActor` is a ready-to-place actor wrapper for an atomic spawn volume. Its root component is a `ULimenAtomicSpawner`, so its box bounds define the spawn region and its component tags can be matched by `ALimenAtomicSpawnManager`. It adds no additional spawning policy or runtime management beyond owning that component.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `AtomicSpawnerComponent` | `TObjectPtr<ULimenAtomicSpawner>` | Created as the `AtomicSpawnerComponent` default subobject | `UPROPERTY(EditAnywhere)`; protected | The spawner volume component, also assigned as the actor's root component in the constructor. |

## Functions

### `ALimenAtomicSpawnerActor`
```cpp
explicit ALimenAtomicSpawnerActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor
* **Parameters:**
  * `ObjectInitializer` — Unreal object initializer forwarded to the parent actor.
* **Returns:** Nothing.
* **Behavior:** Disables actor ticking, creates the `ULimenAtomicSpawner` default subobject named `AtomicSpawnerComponent`, and assigns it to `RootComponent`.

## Lifecycle & Usage Notes

The component is created as part of actor construction and follows the actor's lifetime. Configure the box bounds and component tags on the placed actor; the atomic manager discovers active `ULimenAtomicSpawner` components on world actors. The class declaration has no `LIMENMANAGEDSPAWNS_API` export annotation, so it is not exported for normal cross-module C++ use.

<!-- BUG: ALimenAtomicSpawnerActor has no LIMENMANAGEDSPAWNS_API export macro in its public declaration. -->

## Related
* [Atomic Spawning System](limen-managed-spawns-system-atomic-spawning.md)
* [Quick Start: Atomic Spawning](limen-managed-spawns-quickstart-atomic-spawning.md)
* [Module Overview](limen-managed-spawns-overview.md)