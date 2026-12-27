# ULimenSnapAnchorComponent

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Components/LimenSnapAnchorComponent.h"` |
| **Inherits** | `UArrowComponent` |
| **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

This movable arrow component represents a snap point on an actor that can bind the actor's root to a [`ULimenAnchorPointComponent`](limen-core-api-limen-anchor-point-component.md). It stores the target anchor ID and weak current-anchor reference, snaps the owning actor's transform to the point while preserving the relative offset between its own marker and the owner, and optionally attaches the owner to the anchor. It is the requesting side of the anchor relationship.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnAnchored` | `FActorAchored` | Unbound | `BlueprintAssignable` | No-parameter notification after a successful `AnchorTo`. |
| `TargetAnchorId` | `FName` | `NAME_None` | `EditAnywhere, BlueprintReadWrite, Category="Anchor"` | Anchor ID searched on a target actor by `AnchorToActor`. |
| `AnchorTargetActor` | `TWeakObjectPtr<AActor>` | Null | `EditAnywhere, Category="Debug"` | Target used by the editor debug action. |
| `bAttach` | `bool` | `true` | `EditAnywhere, Category="Debug"` | Attach setting used by the debug action. |

## Functions

### `GetAnchorByTargetId`
```cpp
UFUNCTION(BlueprintCallable)
static ULimenSnapAnchorComponent* GetAnchorByTargetId(const AActor* InActor, const FName& TargetId);
```
* **Specifiers:** `BlueprintCallable`, static.
* **Parameters:** Actor to inspect and target ID to match.
* **Returns:** First snap component on that actor whose `TargetAnchorId` matches; `nullptr` for null actor/no match.
* **Behavior:** Enumerates only snap-anchor components attached to the supplied actor.

### `ULimenSnapAnchorComponent`
```cpp
ULimenSnapAnchorComponent();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Disables ticking, sets target ID to `NAME_None`, enables debug attachment, and makes the component movable.

### `OnComponentDestroyed`
```cpp
virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;
```
* **Specifiers:** C++ override.
* **Parameters:** Hierarchy-destruction flag.
* **Returns:** None.
* **Behavior:** Removes the current anchor without detaching the owner, then calls the base.

### `AnchorTo`
```cpp
UFUNCTION(BlueprintCallable)
virtual void AnchorTo(ULimenAnchorPointComponent* InTarget, bool bAttachToAnchor = true);
```
* **Specifiers:** `BlueprintCallable`, virtual.
* **Parameters:** Target anchor point; whether owner root should attach to it.
* **Returns:** None.
* **Behavior:** Rejects invalid targets, missing owners, same-owner targets, different worlds, and the current anchor. Removes any prior anchor (with default detach), asks the target to accept this component, then stores the weak reference and broadcasts `OnAnchored` on success.

### `AnchorToActor`
```cpp
UFUNCTION(BlueprintCallable)
virtual void AnchorToActor(AActor* InTarget, FName AnchorId, bool bAttachToAnchor = true);
```
* **Specifiers:** `BlueprintCallable`, virtual.
* **Parameters:** Actor to search, desired anchor ID, and attachment choice.
* **Returns:** None.
* **Behavior:** Returns for null/self actor, scans all anchor-point components on the actor, and calls `AnchorTo` for every matching ID. If there are multiple matches, each successful call replaces the previous one.

### `RemoveCurrentAnchor`
```cpp
UFUNCTION(BlueprintCallable)
virtual void RemoveCurrentAnchor(bool bDetachFromAnchor = true);
```
* **Specifiers:** `BlueprintCallable`, virtual.
* **Parameters:** Whether to detach owner root while removing.
* **Returns:** None.
* **Behavior:** No-op if current weak anchor is invalid; otherwise clears local reference first and asks prior anchor to remove this component.

### `GetTargetAnchorId` / `GetCurrentAnchor`
```cpp
virtual const FName& GetTargetAnchorId() const;
ULimenAnchorPointComponent* GetCurrentAnchor() const;
```
* **Specifiers:** First is `BlueprintCallable`; second is C++ only.
* **Parameters:** None.
* **Returns:** Target ID by const reference and current anchor raw pointer (or null if weak reference expired).
* **Behavior:** Read-only accessors.

### Debug editor actions
```cpp
UFUNCTION(CallInEditor, Category="Debug", DisplayName="Anchor To Target")
void DEBUG_AnchorToTarget();
UFUNCTION(CallInEditor, Category="Debug", DisplayName="Remove Anchor")
void DEBUG_RemoveAnchor();
```
* **Specifiers:** `CallInEditor`.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** First anchors to the configured weak target actor using `TargetAnchorId` and `bAttach`; second removes the current anchor with detachment.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnAnchored` | `FActorAchored()` | After `AnchorTo` successfully registers this component with a target point. |

## Lifecycle & Usage Notes

Both components must have valid owners in the same world, and anchors cannot connect two points on the same actor. The target anchor must accept the request; failed requests do not broadcast. Destruction clears this component's relationship without detaching, while explicit removal defaults to detaching and preserving world transform.

## Related
* [Grid Placement](limen-core-system-grid-placement.md)
* [Quick Start](limen-core-quickstart-grid-placement.md)
* [`ULimenAnchorPointComponent`](limen-core-api-limen-anchor-point-component.md)