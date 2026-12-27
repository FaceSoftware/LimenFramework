# ULimenItemWidget

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Widgets/LimenItemWidget.h"` |
 **Inherits** | `ULimenWidget` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenItemWidget` is the base UMG widget for displaying one `ALimenItemBase`. It stores a weak reference to its bound item and calls a native extension hook after binding. `ALimenItemBase::GetItemWidget` can create and bind this widget lazily when an item widget class is configured.

## Properties

No public or protected properties are declared. The bound actor and callback-completion flag are private implementation state.

## Functions

### `ULimenItemWidget`
```cpp
explicit ULimenItemWidget(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor
* **Parameters:** `ObjectInitializer` — Unreal widget initializer.
* **Returns:** A widget with configured default visibility states.
* **Behavior:** Initializes the default visible state to `HitTestInvisible`, applies it immediately, and sets default hidden state to `Collapsed`.

### `BindItem`
```cpp
void BindItem(const ALimenItemBase* InItem);
```
* **Specifiers:** C++ only
* **Parameters:** `InItem` — Item to represent; null is allowed.
* **Returns:** Nothing.
* **Behavior:** Stores a weak reference. If the widget is already constructed, immediately calls `ItemBound` with the stored pointer and marks the binding logic as run.

### `GetBoundItem`
```cpp
const ALimenItemBase* GetBoundItem() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The bound item, or null if unset/expired.
* **Behavior:** Reads the weak reference.

### `NativeConstruct`
```cpp
virtual void NativeConstruct() override;
```
* **Specifiers:** Protected override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the base construct hook and, if binding logic has not yet run, calls `ItemBound(GetBoundItem())` once and marks it complete. This handles binding before widget construction without duplicate callback invocation.

### `ItemBound`
```cpp
virtual void ItemBound(const ALimenItemBase* InItem);
```
* **Specifiers:** Protected C++ virtual hook
* **Parameters:** `InItem` — Current bound item, possibly null.
* **Returns:** Nothing.
* **Behavior:** Empty base hook for subclasses to populate visuals; it is not a Blueprint event.

## Lifecycle & Usage Notes

The weak reference does not keep the item actor alive. Bind either before construction (the hook runs during `NativeConstruct`) or after construction (the hook runs immediately); the internal flag prevents the same initial binding from being handled twice.

## Related
* [Items and Item Actions](limen-interaction-system-items.md)
* [Items Quick Start](limen-interaction-quickstart-items.md)
* [ALimenItemBase](limen-interaction-api-alimen-item-base.md)