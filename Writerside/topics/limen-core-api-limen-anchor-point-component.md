# ULimenAnchorPointComponent

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Components/LimenSnapAnchorComponent.h"` |
| **Inherits** | `UArrowComponent` |
| **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

This movable arrow component is the receiving side of the snap-anchor system. It gives an actor a named anchor point, accepts snap components from other actors in the same world, computes a transform that aligns the requester's anchor marker with this point, and tracks accepted requesters. It emits separate events for accepted anchors and removals.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnNewAnchoredActor` | `FActorAchoredWithActorPtr` | Unbound | `BlueprintAssignable` | Broadcast with a snap component after it is added. |
| `OnActorAnchorRemoved` | `FActorAchoredWithActorPtr` | Unbound | `BlueprintAssignable` | Broadcast with a snap component after it is removed. |
| `AnchorId` | `FName` | `NAME_None` | `EditAnywhere, BlueprintReadOnly, Category="Anchor"` | ID used by `AnchorToActor`. |

Private `AnchoredComponents` stores accepted snap components in a reflected array.

## Functions

### `ULimenAnchorPointComponent`
```cpp
ULimenAnchorPointComponent();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets ID to `NAME_None` and component mobility to movable.

### `OnComponentDestroyed`
```cpp
virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;
```
* **Specifiers:** C++ override.
* **Parameters:** Hierarchy-destruction flag.
* **Returns:** None.
* **Behavior:** Copies the current list and removes each snap component; it detaches requesters only when not destroying a hierarchy, then calls the base.

### `Anchor`
```cpp
UFUNCTION(BlueprintCallable)
virtual bool Anchor(ULimenSnapAnchorComponent* InRequestor, bool bAttachToAnchor = true);
```
* **Specifiers:** `BlueprintCallable`, virtual.
* **Parameters:** Requesting snap component and whether to attach its owner's root to this anchor.
* **Returns:** False for invalid requestor/owner, same owner, or different worlds; true for a new accepted anchor or when already present.
* **Behavior:** For a new request, removes its previous anchor, computes the requester's marker transform relative to its owner, composes the inverse offset with this point's world transform, and sets the owner transform. Optionally attaches owner root preserving world transform, adds requester uniquely, sets its weak current anchor, broadcasts `OnNewAnchoredActor`, and logs. Existing membership returns true without changing attachment mode or transform.

### `RemoveAnchor`
```cpp
UFUNCTION(BlueprintCallable)
virtual void RemoveAnchor(ULimenSnapAnchorComponent* InRequestor, bool bDetachFromAnchor = true);
```
* **Specifiers:** `BlueprintCallable`, virtual.
* **Parameters:** Requester to remove and whether to detach its owner.
* **Returns:** None.
* **Behavior:** No-op when requester is not in the list. Otherwise removes it, clears its current-anchor reference if it points here, optionally detaches a valid owner preserving world transform, then broadcasts `OnActorAnchorRemoved`.

### `HasAnyAnchoredComponents`
```cpp
UFUNCTION(BlueprintCallable)
bool HasAnyAnchoredComponents() const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** None.
* **Returns:** Whether the stored array is nonempty.
* **Behavior:** Checks array length; it does not filter invalid pointers.

### `GetAnchorId` / `GetAnchoredComponents`
```cpp
const FName& GetAnchorId() const;
const TArray<ULimenSnapAnchorComponent*>& GetAnchoredComponents() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Const references to anchor ID and internal requester array.
* **Behavior:** Exposes read-only references; the returned array reference remains tied to this component's lifetime and can change after anchor operations.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnNewAnchoredActor` | `FActorAchoredWithActorPtr(SnapComponent)` | After a new requester is positioned, optionally attached, and recorded. |
| `OnActorAnchorRemoved` | `FActorAchoredWithActorPtr(SnapComponent)` | After a recorded requester is removed; not fired for an unknown requester. |

## Lifecycle & Usage Notes

Each anchor point can accept components from another actor only, in the same world. Anchor point destruction clears relationships and avoids detaching when the entire hierarchy is being destroyed. `HasAnyAnchoredComponents` is a raw count check; invalid entries are not pruned there.

## Related
* [Grid Placement](limen-core-system-grid-placement.md)
* [Quick Start](limen-core-quickstart-grid-placement.md)
* [`ULimenSnapAnchorComponent`](limen-core-api-limen-snap-anchor-component.md)