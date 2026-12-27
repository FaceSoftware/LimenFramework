# ULimenLoadingScreenWidget

 | |
 :--- | :--- |
 **Module** | `LimenLevelTransitions` |
 **Header** | `#include "UMG/LimenLoadingScreenWidget.h"` |
 **Inherits** | `ULimenWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenLoadingScreenWidget` is the UMG presentation surface used by both supplied loading-screen liaisons. It subscribes to the game instance's `ULimenLevelTransitionSubsystem` progress and completion delegates and provides protected virtual hooks for a C++ subclass to react to those notifications. Its display overrides add/remove the underlying Slate widget directly to/from the game viewport at a loading-screen widget level so the presentation can persist across map changes.

The hooks `PSOBatchingUpdated` and `LoadingCompleted` are empty in this base implementation. A custom widget subclass can override them to update its own visual state. See the [subsystem API](limen-level-transitions-api-ulimen-level-transition-subsystem.md) and [parameters API](limen-level-transitions-api-ulimen-loading-screen-parameters.md).

## Properties

This class declares no public or protected data members. Its `bIsShowing` flag is private and tracks whether its show method has successfully added it to the viewport.

## Functions

### `ULimenLoadingScreenWidget`
```cpp
explicit ULimenLoadingScreenWidget(const FObjectInitializer& ObjectInitializer);
```
* **Specifiers:** C++ only
* **Parameters:** `ObjectInitializer` — Unreal object initializer passed to the base widget.
* **Returns:** None.
* **Behavior:** Calls the base constructor, sets widget level to `40`, and initializes its internal showing flag to false.

### `IsShowing`
```cpp
virtual bool IsShowing() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** `true` only when visibility equals the base widget's default visible state and the internal showing flag is true.
* **Behavior:** Combines the widget visibility state with the flag set by `ShowWidgetMethod` and cleared by `HideWidgetMethod`.

### `IsHiding`
```cpp
virtual bool IsHiding() const override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** `true` when visibility equals the base widget's default hidden state or the internal showing flag is false.
* **Behavior:** Treats a widget that has never been shown as hiding.

### `NativeConstruct`
```cpp
virtual void NativeConstruct() override;
```
* **Specifiers:** C++ override; protected
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base implementation. If a game instance and transition subsystem are available, removes this widget's existing bindings from both subsystem delegates and binds `PSOBatchingUpdated` and `LoadingCompleted` to them. It does nothing when either object is unavailable.

### `NativeDestruct`
```cpp
virtual void NativeDestruct() override;
```
* **Specifiers:** C++ override; protected
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base implementation, then removes all bindings for this widget from the subsystem delegates if the game instance and subsystem are still available.

### `PSOBatchingUpdated`
```cpp
virtual void PSOBatchingUpdated(const int32 Total, const int32 Left);
```
* **Specifiers:** C++ only; protected virtual hook
* **Parameters:** `Total` — total PSOs tracked by the backend; `Left` — remaining PSOs.
* **Returns:** None.
* **Behavior:** Empty in the base class. The subsystem invokes it via the PSO progress delegate; subclasses can override it to update progress UI.

### `LoadingCompleted`
```cpp
virtual void LoadingCompleted();
```
* **Specifiers:** C++ only; protected virtual hook
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Empty in the base class. The subsystem invokes it via the completion delegate; subclasses can override it to react to backend completion. The precise notification point depends on the configured liaison.

### `K2_OnPSOBatchingUpdated`
```cpp
void K2_OnPSOBatchingUpdated(int32 Total, int32 Left);
```
* **Specifiers:** `UFUNCTION(BlueprintImplementableEvent, Category="Limen|Loading Screen", meta=(DisplayName="On PSO Batching Updated"))`
* **Parameters:** `Total` — total PSOs tracked by the backend; `Left` — remaining PSOs.
* **Returns:** None.
* **Behavior:** Blueprint extension event called by the widget's PSO handler after the C++ `PSOBatchingUpdated` hook. The base widget does not implement a Blueprint graph or modify progress presentation itself.

### `K2_OnLoadingCompleted`
```cpp
void K2_OnLoadingCompleted();
```
* **Specifiers:** `UFUNCTION(BlueprintImplementableEvent, Category="Limen|Loading Screen", meta=(DisplayName="On Loading Completed"))`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Blueprint extension event called by the widget's completion handler after the C++ `LoadingCompleted` hook. Its timing follows the configured liaison's completion notification policy.

### `ShowWidgetMethod`
```cpp
virtual void ShowWidgetMethod() override;
```
* **Specifiers:** C++ override; private base-widget override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Gets the world's game viewport client and returns without changing state if it is unavailable. Otherwise adds `TakeWidget()` to the viewport at `GetWidgetLevel()`, sets default visible visibility, and marks the widget as showing.

### `HideWidgetMethod`
```cpp
virtual void HideWidgetMethod() override;
```
* **Specifiers:** C++ override; private base-widget override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Removes `TakeWidget()` from the game viewport if one is available, sets default hidden visibility, and clears the showing flag.

## Delegates & Events

This widget declares no delegates. It binds to the two native delegates exposed by `ULimenLevelTransitionSubsystem` during construction and removes its bindings during destruction.

## Lifecycle & Usage Notes

The liaisons create instances from the configured widget class. The Lyra-like backend calls the widget's show/hide workflow and adds it to the world game viewport rather than relying on an ordinary level-owned viewport path; the MoviePlayer backend supplies its Slate widget to MoviePlayer and uses the widget's hide workflow at completion. This presentation is intended to persist across a map transition. If no world viewport exists when `ShowWidgetMethod` runs, it returns before setting visibility or the internal showing flag.

The base notification hooks do not update a progress bar or automatically hide the widget. Add custom presentation in a subclass and configure that subclass on `ULimenLoadingScreenParameters`. The delegate bindings use `RemoveAll(this)` before adding and at teardown, avoiding duplicate bindings for the same widget object.

## Related
* [Loading Screens System](limen-level-transitions-system-loading-screen.md)
* [Loading Screen Quick Start](limen-level-transitions-quickstart-loading-screen.md)
* [Level Transition Subsystem API](limen-level-transitions-api-ulimen-level-transition-subsystem.md)
* [Loading Screen Parameters API](limen-level-transitions-api-ulimen-loading-screen-parameters.md)