# ULimenLoadingScreenParameters

 | |
 :--- | :--- |
 **Module** | `LimenLevelTransitions` |
 **Header** | `#include "Objects/LimenLoadingScreenParameters.h"` |
 **Inherits** | `UDataAsset` |
 **Reflection** | `UCLASS(Blueprintable, NotBlueprintType)` |

## Purpose & Role

`ULimenLoadingScreenParameters` is the per-map data asset consumed by a loading-screen liaison. It selects a `ULimenLoadingScreenWidget` subclass and specifies the behavior, minimum screen duration, and optional dismissal keys. The subsystem settings point to these assets through soft references; a backend synchronously resolves the selected asset at map pre-load and retains it for that transition.

The asset provides read-only C++ accessors for its protected configuration. The MoviePlayer backend applies `ELimenLoadingScreenBehaviour` and dismissal keys; the Lyra-like backend currently does not consult those two settings and instead hides after its work/time checks. See [the enum reference](limen-level-transitions-api-elimen-loading-screen-behaviour.md) and [the backend references](limen-level-transitions-api-ulimen-loading-screen-liaison.md).

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `LoadingScreenWidget` | `TSoftClassPtr<ULimenLoadingScreenWidget>` | `nullptr` | `EditDefaultsOnly` | Widget class displayed during the transition. It is a soft class reference loaded synchronously by `GetLoadingScreenWidgetClass`; a missing or unloadable class prevents widget creation. |
 `Behaviour` | `ELimenLoadingScreenBehaviour` | `ELimenLoadingScreenBehaviour::Timed` | `EditDefaultsOnly` | Selects timed, dismissable, or persistent behavior. The MoviePlayer liaison uses it to decide whether to hold indefinitely or allow input dismissal. |
 `MinimumDisplayTime` | `float` | `3.f` seconds | `EditDefaultsOnly, meta=(EditCondition="Behaviour != ELimenLoadingScreenBehaviour::Persistent", ForceUnits="Seconds")` | Minimum display duration used by the liaison. The MoviePlayer backend starts its hide phase so the hide animation can finish near this time; the Lyra-like backend checks both shown and post-completion time. |
 `PostCompleteDisplayTime` | `float` | `0.f` seconds | `EditDefaultsOnly, meta=(ClampMin="0", ForceUnits="Seconds")` | Additional time to keep the Lyra-like loading screen visible after all loading work completes. The MoviePlayer backend does not read this value. |
 `KeysToDismiss` | `TSet<FKey>` | `{EKeys::SpaceBar}` | `EditDefaultsOnly, meta=(EditCondition="Behaviour != ELimenLoadingScreenBehaviour::Timed")` | Dismissal input keys. In the MoviePlayer backend an empty set means any non-repeat key press or mouse-button press can request dismissal. |

## Functions

### `ULimenLoadingScreenParameters`
```cpp
ULimenLoadingScreenParameters();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Initializes the widget class to null, behavior to `Timed`, minimum display time to `3.f`, and dismissal keys to the space bar.

### `GetLoadingScreenWidgetClass`
```cpp
TSubclassOf<ULimenLoadingScreenWidget> GetLoadingScreenWidgetClass() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The loaded widget class, or a null class if unset or if synchronous loading fails.
* **Behavior:** Calls `LoadSynchronous()` on the soft class reference each time it is queried.

### `GetLoadingScreenBehaviour`
```cpp
ELimenLoadingScreenBehaviour GetLoadingScreenBehaviour() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The configured behavior enum value.
* **Behavior:** Returns the stored value without changing state.

### `CanEverBeDismissed`
```cpp
bool CanEverBeDismissed() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `false` only for `Timed`; `true` for `Dismissable` and `Persistent`.
* **Behavior:** Tests whether the behavior is anything other than `Timed`. The MoviePlayer backend uses this to decide whether to register its skip-input processor; `Persistent` still does not auto-hide after work completes.

### `GetMinimumDisplayTimeSeconds`
```cpp
float GetMinimumDisplayTimeSeconds() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The configured minimum display time in seconds.
* **Behavior:** Returns `MinimumDisplayTime` directly; this accessor does not clamp negative values.

### `GetPostCompleteDisplayTime`
```cpp
float GetPostCompleteDisplayTime() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The configured `PostCompleteDisplayTime` value in seconds.
* **Behavior:** Returns the stored post-completion duration directly. The Lyra-like liaison adds elapsed post-completion time while determining whether the screen should remain visible; the MoviePlayer liaison does not consult this accessor.

### `GetKeysToDismiss`
```cpp
const TSet<FKey>& GetKeysToDismiss() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Const reference to the configured dismissal key set.
* **Behavior:** Does not copy or mutate the set. In the MoviePlayer backend, an empty set is interpreted as any non-repeat key press or mouse-button press.

## Lifecycle & Usage Notes

Create/configure this as a data asset, then reference it from `LoadingScreens` or `DefaultLoadingScreen` in `ULimenLoadingScreenSettings`. Soft references are resolved synchronously during map setup. `GetLoadingScreenWidgetClass` can return null; both backends tolerate a missing widget class, but presentation then has no configured UMG widget.

The `EditCondition` metadata only affects editor presentation; it does not prevent code from reading or setting the values for any behavior. In particular, when using the Lyra-like backend, `Behaviour` and `KeysToDismiss` currently have no effect on its hide policy (see its API page and BUG marker).

## Related
* [Loading Screens System](limen-level-transitions-system-loading-screen.md)
* [Loading Screen Quick Start](limen-level-transitions-quickstart-loading-screen.md)
* [Loading Screen Behavior API](limen-level-transitions-api-elimen-loading-screen-behaviour.md)
* [Loading Screen Settings API](limen-level-transitions-api-ulimen-loading-screen-settings.md)
* [Loading Screen Widget API](limen-level-transitions-api-ulimen-loading-screen-widget.md)