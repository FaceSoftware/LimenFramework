# ULimenGameInstance

| | |
| :--- | :--- |
| **Module** | `Limen` |
| **Header** | `#include "GameInstances/LimenGameInstance.h"` |
| **Inherits** | `UGameInstance` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenGameInstance` is the Limen base class for a project's engine-owned Game Instance. Its public API provides a guarded lookup from a `UWorld` to either the Limen class or another requested `UGameInstance`-derived class. It is useful when callers have a world context but should not duplicate the validity and cast logic.

The class does not configure itself as the project's Game Instance class, add gameplay state, or override Game Instance lifecycle methods. Configure this class or a derived class in project settings if callers expect the Limen-specific overload to succeed.

## Properties

This class declares no public or protected properties or member variables.

## Functions

### `GetGameInstance<GameInstanceClass>`

```cpp
template<typename GameInstanceClass>
static GameInstanceClass* GetGameInstance(UWorld* World);
```

* **Specifiers:** C++ only; static function template.
* **Parameters:**
  * `World` — World whose `UGameInstance` should be queried. A null or invalid world is accepted and results in `nullptr`.
* **Returns:** The world's Game Instance cast to `GameInstanceClass`, or `nullptr` if the world is invalid, has no valid instance, or the instance is not of that type.
* **Behavior:** A compile-time `static_assert` requires `GameInstanceClass` to derive from `UGameInstance`. The function checks `World` with `IsValid`, obtains `World->GetGameInstance()`, casts it, then returns the cast only when it is also valid. It has no side effects.

### `GetGameInstance`

```cpp
static ULimenGameInstance* GetGameInstance(UWorld* World);
```

* **Specifiers:** C++ only; static function.
* **Parameters:**
  * `World` — World to query. A null or invalid world is safe to pass.
* **Returns:** The world's `ULimenGameInstance`, or `nullptr` if unavailable or of another type.
* **Behavior:** Delegates to `GetGameInstance<ULimenGameInstance>(World)`; it does not create or retain the instance.

## Lifecycle & Usage Notes

Unreal owns the `UGameInstance` object's lifetime. `ULimenGameInstance` does not override initialization or teardown methods, and both lookup methods are stateless: they neither create nor retain an instance. The helper reads the world and its game instance without synchronization or thread dispatch. Callers should follow normal Unreal object-access rules and check for `nullptr` before use.

```cpp
ULimenGameInstance* Instance = ULimenGameInstance::GetGameInstance(World);
if (Instance)
{
    // Use the configured Limen game instance.
}
```

## Related

* [Parent System](limen-system-runtime-foundations.md)
* [Quick Start](limen-quickstart-runtime-foundations.md)