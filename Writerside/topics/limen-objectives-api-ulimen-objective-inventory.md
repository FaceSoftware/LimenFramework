# ULimenObjectiveInventory

| | |
| :--- | :--- |
| **Module** | `LimenObjectives` |
| **Header** | `#include "Widgets/LimenObjectiveInventory.h"` |
| **Inherits** | `ULimenGameMenuWidget` |
| **Reflection** | `UCLASS(Abstract, Blueprintable)` |

## Purpose & Role

`ULimenObjectiveInventory` is an abstract Blueprintable menu-widget base that retains a reference to a `ULimenObjectiveComponent`. It provides a binding method, a protected getter for the bound component, and a Blueprint-implementable notification hook so a derived widget can react to binding. The base widget does not itself populate visual elements or subscribe to the component's objective delegates.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `BoundObjectiveComponent` | `TObjectPtr<ULimenObjectiveComponent>` | Null | `UPROPERTY()` (private) | Component currently retained by the widget. Assignment occurs in `BindObjectiveComponent`; it is not automatically discovered from an owner. |

## Functions

### `BindObjectiveComponent`
```cpp
void BindObjectiveComponent(ULimenObjectiveComponent* ObjectiveComponent);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** `ObjectiveComponent` — Component pointer to retain; null is accepted.
* **Returns:** Nothing.
* **Behavior:** Assigns the pointer to `BoundObjectiveComponent`, then calls `OnObjectiveComponentBound` with the supplied pointer. It does not bind component delegates or perform a validity check.

### `GetBoundObjectiveComponent`
```cpp
ULimenObjectiveComponent* GetBoundObjectiveComponent() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)` (protected)
* **Parameters:** None.
* **Returns:** The bound component, or null if no component is retained.
* **Behavior:** Returns the raw pointer held in `BoundObjectiveComponent`.

### `OnObjectiveComponentBound`
```cpp
void OnObjectiveComponentBound(ULimenObjectiveComponent* ObjectiveComponent);
```
* **Specifiers:** `UFUNCTION(BlueprintImplementableEvent)` (protected)
* **Parameters:** `ObjectiveComponent` — The pointer passed to `BindObjectiveComponent`; it may be null.
* **Returns:** Nothing.
* **Behavior:** Blueprint extension event invoked after the property assignment. It has no C++ implementation in the class.

## Lifecycle & Usage Notes

The widget is abstract and intended to be subclassed in Blueprint or C++. Bind it after obtaining the owning actor's objective component. Rebinding replaces the stored pointer and invokes the hook again; passing null clears the stored reference and still invokes the hook. The widget's implementation does not subscribe or unsubscribe from component events.

## Related
* [Objective Tracking](limen-objectives-system-objective-tracking.md)
* [Quick Start: Objective Tracking](limen-objectives-quickstart-objective-tracking.md)
* [Module Overview](limen-objectives-overview.md)
* [`ULimenObjectiveComponent` API Reference](limen-objectives-api-ulimen-objective-component.md)