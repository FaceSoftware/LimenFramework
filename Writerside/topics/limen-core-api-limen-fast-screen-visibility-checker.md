# ULimenFastScreenVisibilityChecker

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Components/LimenFastScreenVisibilityChecker.h"` |
| **Inherits** | `UActorComponent` |
| **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

This component tracks actor visibility using a camera frustum/bounding-box test and, when trace sampling is enabled, line traces across the projected bounds to test occlusion. It evaluates tracked actors each tick and notifies listeners only when visibility changes. Unlike a renderer visibility query, this is a project-side approximation using collision traces; a controller must be supplied explicitly.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnVisibilityUpdated` | `FVisibilityUpdate` | No listeners | Native multicast delegate | Carries actor and new visible state; not a Blueprint-assignable UPROPERTY. |
| `CollisionChannel` | `TEnumAsByte<ECollisionChannel>` | `ECC_Visibility` | `EditAnywhere, BlueprintReadWrite` | Collision channel used by sample traces. |
| `TraceResolution` | `float` | `0.05f` | `EditAnywhere, BlueprintReadWrite, ClampMin=0, ClampMax=1` | Sample density per projected world unit; nonpositive value skips occlusion traces. |
| `MaxTracesPerAxis` | `int32` | `16` | `EditAnywhere, BlueprintReadWrite, ClampMin=1` | Upper cap on horizontal/vertical sample counts. |
| `MaxViewDistance` | `float` | `0.f` | `EditAnywhere, BlueprintReadWrite, ClampMin=0` | Positive value culls actors farther than this distance; zero means unlimited. |
| `bDebugTrace` | `bool` | `false` in editor build | Editor-only `EditAnywhere, BlueprintReadWrite` | Draws line samples and bounds in editor. |
| `bDebugVisibility` | `bool` | Default initialized | Editor-only `EditAnywhere, BlueprintReadWrite` | Emits visibility change logs when enabled. |

## Functions

### `ULimenFastScreenVisibilityChecker`
```cpp
explicit ULimenFastScreenVisibilityChecker(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ constructor.
* **Parameters:** Unreal initializer.
* **Returns:** None.
* **Behavior:** Enables ticking, auto-activates the component, initializes collision channel/resolution/trace cap/distance, and initializes editor trace debug to false. It does not discover a controller.

### `TickComponent`
```cpp
virtual void TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction) override;
```
* **Specifiers:** C++ override.
* **Parameters:** Component tick arguments.
* **Returns:** None.
* **Behavior:** Resolves the cached player controller's camera-manager view; returns if world or view is unavailable. For each valid tracked actor with valid component bounds, checks optional maximum distance and frustum overlap. With positive resolution, projects the bounds into NDC and samples up to `MaxTracesPerAxis` rays; a blocking trace must hit the target actor to count visible. It updates stored state and broadcasts changes after iterating the map.

### `Deactivate`
```cpp
virtual void Deactivate() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** When `ShouldActivate()` is false, sets every stored state false and broadcasts false for every weak entry, including entries previously false or now invalid; then calls the base deactivation.

### `IsVisible`
```cpp
UFUNCTION(BlueprintCallable, Category="Screen Visibility Checker")
bool IsVisible(AActor* Actor) const;
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** Actor must already be tracked.
* **Returns:** Stored visibility state, or false after `ensureAlways`/`checkNoEntry` if it is not tracked.
* **Behavior:** Looks up the weak actor key; this does not perform an immediate visibility test.

### `StartTrackingActor`
```cpp
UFUNCTION(BlueprintCallable, Category="Screen Visibility Checker")
void StartTrackingActor(AActor* Actor);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** Actor to track; invalid actor is ignored.
* **Returns:** None.
* **Behavior:** Adds or resets its stored visibility to false. The first true observation on a later tick broadcasts a transition.

### `StopTrackingActor`
```cpp
UFUNCTION(BlueprintCallable, Category="Screen Visibility Checker")
void StopTrackingActor(AActor* Actor);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** Actor key to remove.
* **Returns:** None.
* **Behavior:** Removes its weak key without broadcasting a final false state.

### `SetPlayerController`
```cpp
UFUNCTION(BlueprintCallable, Category="Screen Visibility Checker")
void SetPlayerController(APlayerController* PC);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** Controller whose `PlayerCameraManager` supplies the view.
* **Returns:** None.
* **Behavior:** Stores a weak reference; visibility ticks cannot resolve a view until the controller and camera manager are valid.

### `ShouldActivate`
```cpp
virtual bool ShouldActivate() const override;
```
* **Specifiers:** Protected C++ override.
* **Parameters:** None.
* **Returns:** Base component activation state and `HasBegunPlay()`.
* **Behavior:** Despite the header comment, it does not check for a controller or camera.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnVisibilityUpdated` | `FVisibilityUpdate(Actor, bIsVisible)` | Tick detects a change from the stored state; deactivation may broadcast false for all tracked entries. |

## Lifecycle & Usage Notes

Call `SetPlayerController` and `StartTrackingActor` before expecting visibility updates. No resolved camera means no tick evaluation and no state change. Nonpositive `TraceResolution` makes the test frustum-only (no occlusion query); positive distance culls use actor bounds. This component's collision tests execute during component tick.

## Related
* [Spatial Sensing](limen-core-system-spatial-sensing.md)
* [Quick Start](limen-core-quickstart-spatial-sensing.md)