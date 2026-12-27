# ULimenMoviePlayerLoadingScreenLiaison

 | |
 :--- | :--- |
 **Module** | `LimenLevelTransitions` |
 **Header** | `#include "Objects/LimenLoadingScreenLiaison.h"` |
 **Inherits** | `ULimenLoadingScreenLiaison` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This concrete liaison delegates transition presentation to Unreal's MoviePlayer. At map pre-load it selects a per-world parameter asset or the configured fallback, creates the widget when possible, and configures MoviePlayer with that widget. Slate pre-ticks drive a state machine that waits for PSO precompiles and async initializers, broadcasts work completion, then applies the configured behavior and minimum display duration before stopping/completing MoviePlayer. Dismissible settings install a Slate input processor for configured keys (or any key/mouse button when the set is empty).

It is the default liaison class selected by `ULimenLoadingScreenSettings`. The class is declared in a public header but has no `LIMENLEVELTRANSITIONS_API` export annotation; external code should treat it as a settings-selected backend rather than a cross-module subclassing API.

## Properties

This class declares no public or protected data members. Its cached state, active widget/parameters, progress delegates, and input processor are private.

## Functions

### `ULimenMoviePlayerLoadingScreenLiaison`
```cpp
ULimenMoviePlayerLoadingScreenLiaison();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Default constructor; runtime delegate setup is performed by `Initialize`.

### `Initialize`
```cpp
virtual void Initialize(
    TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData,
    TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen) override;
```
* **Specifiers:** C++ override
* **Parameters:** `InLoadingScreenData` — subsystem-owned per-map parameter map; `InDefaultLoadingScreen` — subsystem-owned fallback soft reference. The liaison retains these pointers non-owningly while initialized.
* **Returns:** None.
* **Behavior:** First calls `Deinitialize` to clear stale state. If MoviePlayer is enabled, stores the settings pointers, binds playback-started and playback-finished delegates, binds the pre-load-map delegate, and binds Slate's pre-tick when Slate is initialized. If MoviePlayer is disabled, no backend bindings are installed.

### `Deinitialize`
```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Marks the transition inactive/not hiding, increments its transition id so stale asynchronous hide callbacks are ignored, removes the Slate pre-tick and skip input processor when Slate exists, removes the pre-load binding, removes MoviePlayer playback bindings when MoviePlayer is enabled, and resets the widget, selected parameters, and non-owning settings pointers.

### `IsLoadingScreenActive`
```cpp
virtual bool IsLoadingScreenActive() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** The cached active flag.
* **Behavior:** Does not inspect widget visibility; activity follows MoviePlayer playback-started/finished callbacks.

### `GetRemainingPSOs`
```cpp
virtual int32 GetRemainingPSOs() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Cached remaining PSO count when MoviePlayer is enabled, otherwise `0`.
* **Behavior:** Converts the unsigned cache count to `int32` for the public liaison contract.

### `GetTotalPSOs`
```cpp
virtual int32 GetTotalPSOs() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Cached total PSO count when MoviePlayer is enabled, otherwise `0`.
* **Behavior:** Converts the unsigned cache count to `int32`.

### `GetPSOProgressDelegate`
```cpp
virtual FPSOProgress& GetPSOProgressDelegate() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Mutable reference to this liaison's PSO progress delegate.
* **Behavior:** Returns the delegate broadcast when tracked remaining PSOs change.

### `GetLoadingCompletedDelegate`
```cpp
virtual FLoadingCompleted& GetLoadingCompletedDelegate() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Mutable reference to this liaison's completion delegate.
* **Behavior:** Returns the delegate broadcast when the PSO and initializer phase is complete; it does not wait for the movie/widget hide to finish before broadcasting.

### `GetCurrentLoadingScreenParameters`
```cpp
virtual const ULimenLoadingScreenParameters* GetCurrentLoadingScreenParameters() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** Current selected parameters, or `nullptr` if there is no valid selection.
* **Behavior:** Returns the raw pointer from the current `TStrongObjectPtr`.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `FPSOProgress` (inherited) | `void(int32 Total, int32 Remaining)` | During Slate pre-tick after a change in the shader cache's remaining precompile count; total is raised if a newly observed remaining count exceeds the recorded total. PSO sampling is compiled out in editor builds. |
 `FLoadingCompleted` (inherited) | `void()` | Once after PSO work is drained and no actor or registered actor component implementing `ILimenAsyncInitializer` reports work. This occurs before the minimum-display/dismissal phase ends. |

## Lifecycle & Usage Notes

`Initialize` binds callbacks only when `IsMoviePlayerEnabled()` is true. Pre-load map selection matches the map name against both the configured world's long package name and asset name; it synchronously loads the map-specific parameter asset and then the fallback if needed. If neither parameter asset loads, the handler returns without configuring a MoviePlayer screen. If parameters load but the widget class is missing/unloadable or there is no owning game instance, it can still configure MoviePlayer with an empty widget.

MoviePlayer playback callbacks mark the backend active and record platform time. The Slate pre-tick handler performs state-machine work only when active, not already hiding, on the game thread, and MoviePlayer is not currently playing. It resumes and advances PSO batching outside editor builds, checks registered async initializers, and then broadcasts `FLoadingCompleted`. `Persistent` waits indefinitely after that signal; `Timed` waits for the minimum display time; `Dismissable` can request hide through a non-repeat configured key or mouse-button press once work has completed. The skip input processor does not itself impose the minimum-time check.

The hide path runs the loading widget's hide animation/sequence first when a widget exists, then stops and force-completes MoviePlayer. Transition IDs guard against stale hide callbacks from an earlier map transition. Playback-finished cleanup releases the widget and selected settings. Use on the game thread; the state machine explicitly returns when it is not running on that thread.

## Related
* [Loading Screens System](limen-level-transitions-system-loading-screen.md)
* [Loading Screen Quick Start](limen-level-transitions-quickstart-loading-screen.md)
* [Loading Screen Liaison API](limen-level-transitions-api-ulimen-loading-screen-liaison.md)
* [Loading Screen Parameters API](limen-level-transitions-api-ulimen-loading-screen-parameters.md)