# ULimenLoadingScreenLiaison

 | |
 :--- | :--- |
 **Module** | `LimenLevelTransitions` |
 **Header** | `#include "Objects/LimenLoadingScreenLiaison.h"` |
 **Inherits** | `UObject` |
 **Reflection** | `UCLASS(Abstract)` |

## Purpose & Role

`ULimenLoadingScreenLiaison` is the abstract backend boundary between `ULimenLevelTransitionSubsystem` and presentation/runtime mechanisms. It accepts map-specific and default loading-screen data, reports activity and PSO counts, exposes the current screen parameters, and provides delegates for progress and completion. The subsystem owns the selected liaison and invokes its initialization and teardown methods.

The two supplied backends are [`ULimenLyraLikeLoadingScreenLiaison`](limen-level-transitions-api-ulimen-lyra-like-loading-screen-liaison.md), which drives a viewport widget through game ticking, and [`ULimenMoviePlayerLoadingScreenLiaison`](limen-level-transitions-api-ulimen-movie-player-loading-screen-liaison.md), which delegates presentation to Unreal's MoviePlayer. A project can select a compatible backend class in [loading-screen settings](limen-level-transitions-api-ulimen-loading-screen-settings.md).

## Properties

This abstract base declares no public or protected data members. Its delegate types and accessors are documented below.

## Functions

### `GetWorld`
```cpp
virtual UWorld* GetWorld() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** The outer object's world, or `nullptr` when there is no outer.
* **Behavior:** Resolves the world through `GetOuter()->GetWorld()` when an outer exists.

### `Initialize`
```cpp
virtual void Initialize(
    TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData,
    TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen) PURE_VIRTUAL();
```
* **Specifiers:** C++ only; backend implementation required
* **Parameters:** `InLoadingScreenData` — pointer to the subsystem-owned per-world parameter map; `InDefaultLoadingScreen` — pointer to the subsystem-owned fallback parameter reference. The base does not take ownership of either pointer.
* **Returns:** None.
* **Behavior:** Contract for binding to map-load/runtime events and preparing the concrete backend. Concrete implementations must define how and when screens are displayed.

### `Deinitialize`
```cpp
virtual void Deinitialize() PURE_VIRTUAL();
```
* **Specifiers:** C++ only; backend implementation required
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Contract for releasing backend state and unbinding runtime callbacks before the subsystem releases the object.

### `IsLoadingScreenActive`
```cpp
virtual bool IsLoadingScreenActive() const PURE_VIRTUAL(ULimenLoadingScreenBackend::IsLoadingScreenActive, return false;);
```
* **Specifiers:** C++ only; backend implementation required
* **Parameters:** None.
* **Returns:** Whether the concrete backend currently considers its transition screen active.
* **Behavior:** Abstract query; concrete implementations define the active-state source.

### `GetRemainingPSOs`
```cpp
virtual int32 GetRemainingPSOs() const PURE_VIRTUAL(ULimenLoadingScreenBackend::GetPSOsLeft, return 0;);
```
* **Specifiers:** C++ only; backend implementation required
* **Parameters:** None.
* **Returns:** Number of shader pipeline cache precompiles remaining according to the backend.
* **Behavior:** Abstract query. The provided backends return their cached current-transition counts.

### `GetTotalPSOs`
```cpp
virtual int32 GetTotalPSOs() const PURE_VIRTUAL(ULimenLoadingScreenBackend::GetTotalPSOs, return 0;);
```
* **Specifiers:** C++ only; backend implementation required
* **Parameters:** None.
* **Returns:** Total PSO precompiles tracked for the current transition.
* **Behavior:** Abstract query.

### `GetPSOProgressDelegate`
```cpp
virtual FPSOProgress& GetPSOProgressDelegate() PURE_VIRTUAL(ULimenLoadingScreenBackend::GetPSOProgressDelegate, static FPSOProgress Temp; return Temp;);
```
* **Specifiers:** C++ only; backend implementation required
* **Parameters:** None.
* **Returns:** Mutable reference to the backend's PSO progress multicast delegate.
* **Behavior:** Allows the subsystem to bind/unbind progress forwarding. The base fallback is only a `PURE_VIRTUAL` fallback; a usable backend must return its own delegate.

### `GetLoadingCompletedDelegate`
```cpp
virtual FLoadingCompleted& GetLoadingCompletedDelegate() PURE_VIRTUAL(ULimenLoadingScreenBackend::GetLoadingCompletedDelegate, static FLoadingCompleted Temp; return Temp;);
```
* **Specifiers:** C++ only; backend implementation required
* **Parameters:** None.
* **Returns:** Mutable reference to the backend's completion multicast delegate.
* **Behavior:** Allows the subsystem to bind/unbind completion forwarding. A usable backend must return its own delegate rather than rely on the base fallback.

### `GetCurrentLoadingScreenParameters`
```cpp
virtual const ULimenLoadingScreenParameters* GetCurrentLoadingScreenParameters() const PURE_VIRTUAL(ULimenLoadingScreenBackend::GetCurrentLoadingScreenParameters, return nullptr;);
```
* **Specifiers:** C++ only; backend implementation required
* **Parameters:** None.
* **Returns:** The parameters selected for the current transition, or `nullptr` if there is no current selection.
* **Behavior:** Abstract query; the supplied implementations return their currently held strong object reference.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `FPSOProgress` | `void(int32 Total, int32 Remaining)` | Concrete backends broadcast when their tracked PSO progress changes. |
 `FLoadingCompleted` | `void()` | Concrete backends broadcast according to their completion policy; see each backend's API page because notification timing differs. |

These are native multicast delegate types declared inside the liaison class, not `UDELEGATE`/Blueprint events.

## Lifecycle & Usage Notes

Do not instantiate this abstract class directly. The subsystem creates the configured concrete class as a transient object outered to itself, binds the two delegates, then calls `Initialize` with pointers to its own settings storage. The liaison must not retain these pointers beyond the subsystem lifetime, and must remove callbacks/release backend resources from `Deinitialize`.

## Related
* [Loading Screens System](limen-level-transitions-system-loading-screen.md)
* [Loading Screen Quick Start](limen-level-transitions-quickstart-loading-screen.md)
* [Level Transition Subsystem API](limen-level-transitions-api-ulimen-level-transition-subsystem.md)
* [Lyra-like Liaison API](limen-level-transitions-api-ulimen-lyra-like-loading-screen-liaison.md)
* [MoviePlayer Liaison API](limen-level-transitions-api-ulimen-movie-player-loading-screen-liaison.md)