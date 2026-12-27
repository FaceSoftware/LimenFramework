# ULimenLevelTransitionSubsystem

 | |
 :--- | :--- |
 **Module** | `LimenLevelTransitions` |
 **Header** | `#include "Subsystems/LimenLevelTransitionSubsystem.h"` |
 **Inherits** | `UGameInstanceSubsystem` |
 **Reflection** | `UCLASS(Config="Limen")` |

## Purpose & Role

`ULimenLevelTransitionSubsystem` owns one configured loading-screen liaison for a game instance. It copies the per-world and fallback parameter references from `ULimenLoadingScreenSettings`, instantiates the chosen backend, and relays the backend's PSO-progress and loading-completed notifications to listeners. Query methods expose the backend's current activity, PSO counts, and selected parameters without requiring callers to know which liaison implementation is configured.

The subsystem is created only when the superclass permits it, a valid liaison class is configured, editor display is enabled when running an editor build, and the process is neither a dedicated server nor a commandlet. See [Loading Screen Settings](limen-level-transitions-api-ulimen-loading-screen-settings.md) and [Loading Screen Liaison](limen-level-transitions-api-ulimen-loading-screen-liaison.md).

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnPSOProgressUpdated` | `ULimenLoadingScreenLiaison::FPSOProgress` | Empty delegate | C++ member | Broadcast with `(Total, Remaining)` when the backend reports PSO progress. |
 `OnLoadingCompleted` | `ULimenLoadingScreenLiaison::FLoadingCompleted` | Empty delegate | C++ member | Broadcast when the backend reports completion. The exact point differs by backend: the ticked backend broadcasts when it hides the screen, while the MoviePlayer backend broadcasts after PSO and initializer work drains, before its minimum-duration/hide phase. |

## Functions

### `ULimenLevelTransitionSubsystem`
```cpp
ULimenLevelTransitionSubsystem();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Default constructor; initialization work is performed by `Initialize`.

### `ShouldCreateSubsystem`
```cpp
virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
```
* **Specifiers:** C++ override
* **Parameters:** `Outer` — outer object passed by the subsystem framework.
* **Returns:** `false` if the superclass rejects creation, the configured liaison class is null or fails synchronous loading, editor display is disabled in an editor build, or the process is a dedicated server or commandlet; otherwise `true`.
* **Behavior:** Reads the class and editor option from `ULimenLoadingScreenSettings`. The class soft reference is synchronously loaded to ensure it is valid before subsystem creation.

### `Initialize`
```cpp
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
```
* **Specifiers:** C++ override
* **Parameters:** `Collection` — subsystem collection supplied by Unreal Engine.
* **Returns:** None.
* **Behavior:** Calls the superclass, copies the map-specific and fallback soft references from developer settings, then synchronously loads the liaison class. It returns without creating a backend if the class is absent or abstract. Otherwise it creates a transient liaison owned by this subsystem, binds its progress and completion delegates to the protected forwarding methods, and initializes it with pointers to the subsystem-owned copies of the settings.

### `Deinitialize`
```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** If a backend exists, removes both delegate bindings using their stored handles, calls the backend's `Deinitialize`, and releases its strong object reference. Then calls the superclass implementation.

### `IsLoadingScreenActive`
```cpp
bool IsLoadingScreenActive() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Level Transition Subsystem")`
* **Parameters:** None.
* **Returns:** `true` when the backend reports an active loading screen; `false` when there is no backend or it is inactive.
* **Behavior:** Forwards the query to the backend when valid.

### `GetPSOsLeft`
```cpp
int32 GetPSOsLeft() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Level Transition Subsystem")`
* **Parameters:** None.
* **Returns:** The backend's remaining PSO precompile count, or `0` when no backend exists.
* **Behavior:** Forwards the query without changing state.

### `GetTotalPSOs`
```cpp
int32 GetTotalPSOs() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Level Transition Subsystem")`
* **Parameters:** None.
* **Returns:** The backend's total PSO count for the current transition, or `0` when no backend exists.
* **Behavior:** Forwards the query without changing state.

### `GetCurrentLoadingScreenParameters`
```cpp
const ULimenLoadingScreenParameters* GetCurrentLoadingScreenParameters() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Level Transition Subsystem")`
* **Parameters:** None.
* **Returns:** The selected transition parameters, or `nullptr` when no backend or current selection exists.
* **Behavior:** Forwards the query to the backend. The returned pointer is owned by the backend's strong reference; callers should not retain it past the transition/backend lifetime.

### `BackendPSOProgressNotify`
```cpp
virtual void BackendPSOProgressNotify(int32 Total, int32 Remaining);
```
* **Specifiers:** C++ only; protected virtual hook
* **Parameters:** `Total` — total PSOs tracked; `Remaining` — PSOs still pending.
* **Returns:** None.
* **Behavior:** Broadcasts both values through `OnPSOProgressUpdated`. Subclasses may override to extend handling.

### `BackendLoadingCompletedNotify`
```cpp
virtual void BackendLoadingCompletedNotify();
```
* **Specifiers:** C++ only; protected virtual hook
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Broadcasts `OnLoadingCompleted` when the liaison signals completion.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnPSOProgressUpdated` | `void(int32 Total, int32 Remaining)` | When the backend broadcasts a PSO count update; backend policies determine when counts change. |
 `OnLoadingCompleted` | `void()` | When the backend calls its completion delegate. The ticked backend does this while hiding; MoviePlayer does this once its PSO and async-initializer phase is done. |

## Lifecycle & Usage Notes

The game-instance subsystem framework calls `ShouldCreateSubsystem`, then `Initialize`; teardown calls `Deinitialize`. The subsystem retains the copied settings and backend while initialized. A null or unloadable class is rejected by `ShouldCreateSubsystem`; if the loaded class is abstract, the subsystem can still be created but `Initialize` returns without a backend, and its query methods return their documented empty values. The class soft reference is loaded synchronously.

To query from an object with a game instance, use `GetGameInstance()->GetSubsystem<ULimenLevelTransitionSubsystem>()` after checking the game instance and returned pointer. A subsystem can be absent in editor, server, or commandlet contexts as described above.

## Related
* [Loading Screens System](limen-level-transitions-system-loading-screen.md)
* [Loading Screen Quick Start](limen-level-transitions-quickstart-loading-screen.md)
* [Loading Screen Liaison API](limen-level-transitions-api-ulimen-loading-screen-liaison.md)
* [Loading Screen Settings API](limen-level-transitions-api-ulimen-loading-screen-settings.md)