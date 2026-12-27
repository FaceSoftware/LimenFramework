# TLimenTickable

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Utils/LimenUtils.h"` |
| **Inherits** | Plain C++ class template |
| **Reflection** | Plain C++ |

## Purpose & Role

`Limen::TLimenTickable<TArgs...>` binds a callable to Unreal's global `FWorldDelegates::OnWorldTickEnd` delegate and invokes it on world tick-end notifications until it reports completion. It is a lightweight, caller-owned tick helper, not an `UActorComponent` and not a worker-thread abstraction. Use it for delegate-driven repeated work that can be stopped explicitly or by returning `true` from the callable.

## Properties

The callable, argument tuple, delegate handle, and cached ticking flag are private implementation state; there are no public or protected data members.

## Functions

### `TLimenTickable`
```cpp
TLimenTickable();
~TLimenTickable();
```
* **Specifiers:** C++ constructor/destructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Constructs in a stopped state. Destruction calls `Stop()` to remove an active world-tick binding.

### `Start`
```cpp
void Start();
```
* **Specifiers:** C++ method.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Does nothing if a valid delegate handle already exists; otherwise adds a lambda to `OnWorldTickEnd`. The lambda invokes the stored functor with `DeltaSeconds` followed by the stored tuple values, and calls `Stop()` when the functor returns `true`.

### `Stop`
```cpp
void Stop();
```
* **Specifiers:** C++ method.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** If bound, removes this instance's callback from `OnWorldTickEnd` and resets its delegate handle. Calling it while stopped has no effect.

### `IsTicking`
```cpp
bool IsTicking() const;
```
* **Specifiers:** C++ const method.
* **Parameters:** None.
* **Returns:** Whether the stored world-tick delegate handle is valid.
* **Behavior:** Refreshes a mutable cached flag from the delegate handle and returns it.

### `operator=`
```cpp
TLimenTickable& operator=(const TFunction<bool(float, TArgs...)>& InFunctor);
```
* **Specifiers:** C++ assignment operator.
* **Parameters:** `InFunctor` — callback receiving delta seconds and the template argument tuple, returning `true` when ticking should finish.
* **Returns:** Reference to this instance.
* **Behavior:** Stops any existing binding, stores the new callback, then starts ticking.

## Lifecycle & Usage Notes

The object must outlive its active delegate binding; its destructor unbinds, but callers should still stop it before invalidating state captured by the functor. The delegate callback receives world tick-end notifications and does not filter by the `World` argument, so an active instance may run once for each ticking world. The argument tuple is default-constructed internally and no public constructor or setter supplies runtime `TArgs` values. It is declared as `TTuple<TDecay<TArgs>...>` rather than using the decayed trait's `Type`; verify non-empty `TArgs` instantiations before relying on them.

## Related
* [Core Utilities](limen-core-system-core-utilities.md)
* [Quick Start](limen-core-quickstart-core-utilities.md)