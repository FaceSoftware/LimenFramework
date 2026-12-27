# ULimenLyraLikeLoadingScreenLiaison

 | |
 :--- | :--- |
 **Module** | `LimenLevelTransitions` |
 **Header** | `#include "Objects/LimenLoadingScreenLiaison.h"` |
 **Inherits** | `ULimenLoadingScreenLiaison`, `FTickableGameObject` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This concrete liaison presents a `ULimenLoadingScreenWidget` directly in the game viewport and drives the transition from its conditional `FTickableGameObject` tick. It subscribes to global pre-load and post-load map delegates, selects a parameter asset from the destination map name (falling back to the configured default), and keeps the screen while the map is preloading, streaming remains pending, shader PSOs remain, async-initializer actors/components report work, or the configured minimum-time checks have not elapsed.

The class is declared in a public header but has no `LIMENLEVELTRANSITIONS_API` export annotation. Its state and transition helpers are private; use the configured liaison selection rather than depending on its implementation details from another module.

## Properties

This class declares no public or protected data members. Its cached configuration, widget pointer, progress delegates and timing/state flags are private implementation state.

## Functions

### `ULimenLyraLikeLoadingScreenLiaison`
```cpp
ULimenLyraLikeLoadingScreenLiaison();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Constructs the `FTickableGameObject` with ticking initially set to `Never`; `Initialize` later switches the tick type to conditional.

### `Initialize`
```cpp
virtual void Initialize(
    TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData,
    TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen) override;
```
* **Specifiers:** C++ override
* **Parameters:** `InLoadingScreenData` — subsystem-owned per-map settings map; `InDefaultLoadingScreen` — subsystem-owned fallback reference. Both pointers are checked and retained non-owningly.
* **Returns:** None.
* **Behavior:** Removes existing bindings for this object from `PreLoadMapWithContext` and `PostLoadMapWithWorld`, adds the handlers again, stores the settings pointers, and enables conditional ticking.

### `Deinitialize`
```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Disables ticking, force-hides and releases the widget if valid, resets selected parameters and cached transition state, clears the non-owning settings pointers, unregisters the input preprocessor if present, and removes both map delegate bindings.

### `IsLoadingScreenActive`
```cpp
virtual bool IsLoadingScreenActive() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** `true` only when the weak widget reference is valid and the widget is visible.
* **Behavior:** Tests both pointer validity and widget visibility.

### `GetRemainingPSOs`
```cpp
virtual int32 GetRemainingPSOs() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** The cached number of remaining PSOs.
* **Behavior:** Returns `Cache.PSOsLeft`; in editor builds the PSO tracking code is compiled out, so this cache remains zero.

### `GetTotalPSOs`
```cpp
virtual int32 GetTotalPSOs() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** The cached total number of PSOs for the transition.
* **Behavior:** Returns `Cache.TotalPSOs`; in editor builds PSO tracking is compiled out.

### `GetPSOProgressDelegate`
```cpp
virtual FPSOProgress& GetPSOProgressDelegate() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Mutable reference to this liaison's progress delegate.
* **Behavior:** Returns the delegate broadcast when the remaining precompile count changes.

### `GetLoadingCompletedDelegate`
```cpp
virtual FLoadingCompleted& GetLoadingCompletedDelegate() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Mutable reference to this liaison's completion delegate.
* **Behavior:** Returns the delegate broadcast when the widget is hidden after work and timing requirements are satisfied.

### `GetCurrentLoadingScreenParameters`
```cpp
virtual const ULimenLoadingScreenParameters* GetCurrentLoadingScreenParameters() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** The strongly held current parameter asset, or `nullptr` if none is selected.
* **Behavior:** Returns the current strong object's raw pointer without loading another asset.

### `IsTickableWhenPaused`
```cpp
virtual bool IsTickableWhenPaused() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Always `true`.
* **Behavior:** Allows the loading screen update to continue when gameplay is paused.

### `IsTickableInEditor`
```cpp
virtual bool IsTickableInEditor() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Always `false`.
* **Behavior:** Prevents this tickable from ticking in editor worlds.

### `GetTickableGameObjectWorld`
```cpp
virtual UWorld* GetTickableGameObjectWorld() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** The liaison's `GetWorld()` result, which is the outer object's world or `nullptr`.
* **Behavior:** Associates the tickable with the outer subsystem's world.

### `Tick`
```cpp
virtual void Tick(float DeltaTime) override;
```
* **Specifiers:** C++ override
* **Parameters:** `DeltaTime` — elapsed tick time in seconds.
* **Returns:** None.
* **Behavior:** Forwards to the internal loading-screen state machine. That state machine increments shown time, samples PSO progress outside editor builds, ensures PSO batching resumes when pending work is stuck paused, and shows or hides the widget based on transition state and pending work.

### `GetTickableTickType`
```cpp
virtual ETickableTickType GetTickableTickType() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** `ETickableTickType::Conditional`.
* **Behavior:** Reports conditional ticking; `IsTickable` controls whether the object is eligible on a given tick.

### `IsTickable`
```cpp
virtual bool IsTickable() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** The result of `IsLoadingScreenActive()`.
* **Behavior:** Stops periodic state-machine ticks while the screen is inactive.

### `GetStatId`
```cpp
virtual TStatId GetStatId() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** The tick stat identifier declared for the loading-screen tickable group.
* **Behavior:** Supplies Unreal's profiling identifier for this tickable.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `FPSOProgress` (inherited) | `void(int32 Total, int32 Remaining)` | When the non-editor PSO remaining count changes during ticking; the reported total is increased if a later remaining value exceeds the prior total. |
 `FLoadingCompleted` (inherited) | `void()` | When `HideLoadingScreen` runs after the widget ceases to be needed. This is after preloading/streaming, pending async initializers, PSOs, and minimum/post-complete display checks clear. |

## Lifecycle & Usage Notes

The subsystem calls `Initialize` and `Deinitialize`; do not call the map handlers directly. The backend keeps raw pointers to settings storage owned by the subsystem, a strong reference to the selected parameter asset, and a weak reference to its widget. Map matching checks that the load path contains both the soft world's long package name and asset name; if no matching parameter asset loads, the fallback is synchronously loaded.

On pre-load it resets cached state, selects parameters, marks preloading active, and may perform an immediate state-machine pass. Post-load clears the preload flag and requests a full garbage collection. Display requires valid settings, a world/game instance/viewport, initialized Slate, and a loadable widget class. During active display it tracks shader PSOs only outside editor builds, polls registered actors and registered components for `ILimenAsyncInitializer`, and checks streaming levels. It ticks while paused but not in editor.

`ELimenLoadingScreenBehaviour` and `KeysToDismiss` are not consulted by this backend. As written, it does not honor `Dismissable`/`Persistent` or dismiss-key configuration; it hides when its loading-work and time conditions clear.

<!-- BUG: The Lyra-like backend ignores ELimenLoadingScreenBehaviour and KeysToDismiss, so the public behavior/dismissal settings do not control this backend's hide policy. -->

## Related
* [Loading Screens System](limen-level-transitions-system-loading-screen.md)
* [Loading Screen Quick Start](limen-level-transitions-quickstart-loading-screen.md)
* [Loading Screen Liaison API](limen-level-transitions-api-ulimen-loading-screen-liaison.md)
* [Loading Screen Parameters API](limen-level-transitions-api-ulimen-loading-screen-parameters.md)