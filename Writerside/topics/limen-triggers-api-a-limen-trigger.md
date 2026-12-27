# ALimenTrigger

 | |
 :--- | :--- |
 **Module** | `LimenTriggers` |
 **Header** | `#include "Triggers/LimenTrigger.h"` |
 **Inherits** | `ALimenGameplayActor` |
 **Reflection** | `UCLASS(Abstract, NotBlueprintable)` |

## Purpose & Role

`ALimenTrigger` is the abstract actor base for box-shaped collision triggers in LimenTriggers. It creates and owns the box collision component, makes it the actor root, and connects its overlap and hit delegates to overridable C++ handlers when play begins. The class does not decide what an overlap means: its default handlers only log the event, leaving derived classes to implement gameplay responses.

The class is marked `Abstract` and `NotBlueprintable`, so it is intended to be subclassed in C++, not placed directly as a concrete Blueprint class. Use `GetCollisionComponent()` to access the volume when configuring or inspecting a derived trigger.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `CollisionComponent` | `TObjectPtr<UBoxComponent>` | Created as the `TriggerArea` default subobject | `EditDefaultsOnly, BlueprintGetter="GetCollisionComponent", Category="Limen|Components"` | The box volume used for overlaps and hits. The constructor enables overlap events and rigid-body hit notifications and assigns it as `RootComponent`. It is guarded before delegate binding and unbinding. |

## Functions

### `ALimenTrigger`

```cpp
ALimenTrigger();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Enables actor ticking and overlap generation during level streaming, creates the `TriggerArea` box component, enables overlap generation and rigid-body collision notifications on it, and assigns it as the root component.

### `BeginPlay`

```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the parent implementation, then returns without binding if the collision component is null. Otherwise, adds unique dynamic bindings from the box component's begin-overlap, end-overlap, and hit delegates to `ComponentBeginOverlap`, `ComponentEndOverlap`, and `ComponentHit` respectively. The handlers are not bound by this class before `BeginPlay`.

### `EndPlay`

```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** C++ override
* **Parameters:** `EndPlayReason` — The actor end-play reason forwarded to the parent implementation.
* **Returns:** None.
* **Behavior:** If the collision component exists, removes this actor's three dynamic delegate bindings. Then calls the parent implementation with `EndPlayReason`.

### `GetCollisionComponent`

```cpp
UBoxComponent* GetCollisionComponent() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Triggers")`
* **Parameters:** None.
* **Returns:** The stored box component pointer, or `nullptr` if the `TObjectPtr` is unset.
* **Behavior:** Returns `CollisionComponent.Get()` without changing state.

### `ComponentBeginOverlap`

```cpp
virtual void ComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                   UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                   const FHitResult& SweepResult);
```
* **Specifiers:** `UFUNCTION()`; protected virtual C++ extension point
* **Parameters:** The overlapped component, actor and component entering the volume, body index, sweep flag, and sweep result are supplied by the component overlap delegate.
* **Returns:** None.
* **Behavior:** The base implementation logs `Triggered: OnBeginOverlap` with the `LogLimenCore` category and this actor as the logging context. It does not filter the other actor or invoke a parent implementation.

### `ComponentEndOverlap`

```cpp
virtual void ComponentEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                  UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
```
* **Specifiers:** `UFUNCTION()`; protected virtual C++ extension point
* **Parameters:** The overlapped component, actor and component leaving the volume, and body index are supplied by the component overlap delegate.
* **Returns:** None.
* **Behavior:** The base implementation logs `Triggered: OnEndOverlap` with the `LogLimenCore` category and this actor as the logging context. It does not filter the other actor or invoke a parent implementation.

### `ComponentHit`

```cpp
virtual void ComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
                          FVector NormalImpulse, const FHitResult& Hit);
```
* **Specifiers:** `UFUNCTION()`; protected virtual C++ extension point
* **Parameters:** The hit component, other actor and component, normal impulse, and hit result are supplied by the component hit delegate.
* **Returns:** None.
* **Behavior:** The base implementation logs `Triggered: OnHit` with the `LogLimenCore` category and this actor as the logging context. It does not inspect the hit data or invoke a parent implementation.

## Lifecycle & Usage Notes

The collision component is created in the actor constructor. Delegate bindings are installed in `BeginPlay`, after the parent `BeginPlay`, and removed in `EndPlay` before the parent `EndPlay`; both operations tolerate a null component. To add behavior, derive a concrete C++ actor and override the protected virtual callbacks. If an override needs the base logging behavior, call the corresponding `Super` method explicitly; the base implementations do not broadcast a separate trigger event.

```cpp
UCLASS()
class AMyTrigger : public ALimenTrigger
{
    GENERATED_BODY()

protected:
    virtual void ComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                       UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                       const FHitResult& SweepResult) override
    {
        Super::ComponentBeginOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep,
                                     SweepResult);
        // Add the derived trigger's response here.
    }
};
```

The constructor enables actor ticking, but this class does not implement a tick function. Collision responses and box extent are not set in the implementation shown here; configure the component as needed for the derived trigger.

## Related
* [Collision Triggers](limen-triggers-system-collision-triggers.md)
* [Quick Start: Collision Triggers](limen-triggers-quickstart-collision-triggers.md)
* [LimenTriggers Module Overview](limen-triggers-overview.md)