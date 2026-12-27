# ULimenConeTraceComponent

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Components/LimenConeTraceComponent.h"` |
| **Inherits** | `UActorComponent` |
| **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

This component tracks actors explicitly added to it and determines each tick whether their actor locations fall within a forward cone and have clear line of sight to the owner. It broadcasts transitions rather than every-frame state. It is not a general overlap component: it tests actor origins and uses a line trace for occlusion. Its implementation uses `FConeData` angle and height but takes the apex and forward direction from the owner actor, ignoring `FConeData`'s apex and orientation fields.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnConeCollisionUpdate` | `FActorConeUpdate` | Unbound | `BlueprintAssignable` | Broadcasts actor pointer and new inside/outside state. |
| `LineTraceCollisionChannel` | `TEnumAsByte<ECollisionChannel>` | channel value `0` | `EditDefaultsOnly` | Trace channel for the line-of-sight test. |

Private geometry, query parameters, tracked actor map, and ignore list are implementation state; the actor map and ignore list are reflected for GC.

## Functions

### `ULimenConeTraceComponent`
```cpp
explicit ULimenConeTraceComponent(const FObjectInitializer& ObjectInitializer);
```
* **Specifiers:** C++ constructor.
* **Parameters:** Unreal initializer.
* **Returns:** None.
* **Behavior:** Enables ticking at `0.015625` seconds, initializes invalid cone data, and sets trace channel to numeric value zero.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base and initializes the trace-ignore array with a null slot followed by the owner actor.

### `TickComponent`
```cpp
virtual void TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction) override;
```
* **Specifiers:** C++ override.
* **Parameters:** Component tick arguments.
* **Returns:** None.
* **Behavior:** Calls the base, returns when inactive, removes null map keys, and returns if cone geometry is invalid. For each valid tracked actor, ignores that actor and the owner during a line trace; broadcasts only when the cone/visibility result differs from the stored state.

### `AddLineTraceActorToIgnore`
```cpp
void AddLineTraceActorToIgnore(AActor* Actor);
```
* **Specifiers:** C++ only.
* **Parameters:** Actor to add to line-trace ignores; null/duplicates are not filtered.
* **Returns:** None.
* **Behavior:** Appends actor to the ignore array, which is used by subsequent trace checks.

### `AddActorToCheck`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen|Cone Trace")
void AddActorToCheck(AActor* InActor);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** Actor to track; validity is not checked at insertion.
* **Returns:** None.
* **Behavior:** Adds or overwrites the actor's tracked state with false.

### `Activate` / `Deactivate`
```cpp
virtual void Activate(bool bReset) override;
virtual void Deactivate() override;
```
* **Specifiers:** C++ overrides.
* **Parameters:** Activation reset flag for `Activate`; none for `Deactivate`.
* **Returns:** None.
* **Behavior:** `Activate` only calls the superclass; it does not reset tracked states despite the header comment. `Deactivate` calls the superclass, then resets each true tracked state to false and broadcasts the exit transition.

### `SetConeData`
```cpp
void SetConeData(const FConeData& InConeData);
```
* **Specifiers:** C++ only.
* **Parameters:** Cone geometry; validity is checked later in tick, not here.
* **Returns:** None.
* **Behavior:** Copies the input to the component's cone. Only its angle and height affect `IsActorInCone`; apex and orientation are not consulted.

### `IsActorInCone`
```cpp
bool IsActorInCone(const AActor* Test);
```
* **Specifiers:** Private C++ helper.
* **Parameters:** Actor to test.
* **Returns:** True if its origin is within `FConeData::GetHeight()`, inside half of `FConeData::GetAngle()` around owner forward, and unobstructed by the configured trace channel.
* **Behavior:** Checks distance first, compares normalized direction with owner forward using `acos(dot)`, rejects angle greater than or equal to half the full cone angle, then line-traces from owner location to test actor location. The cone apex/orientation are ignored; it tests a point, not actor bounds.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnConeCollisionUpdate` | `FActorConeUpdate(Actor, bIsInside)` | Tick detects an inside/outside transition; deactivation also broadcasts `false` for tracked actors previously marked inside. |

## Lifecycle & Usage Notes

Provide a valid `FConeData` before tracking is evaluated; invalid data causes tick to return without state changes. Add actors explicitly. The component ticks on the game thread, and the trace collision channel should be chosen to match desired occluders. Deactivation clears true states but leaves the tracked actors in the map.

## Related
* [Spatial Sensing](limen-core-system-spatial-sensing.md)
* [Quick Start](limen-core-quickstart-spatial-sensing.md)
* [`FConeData`](limen-core-api-f-cone-data.md)