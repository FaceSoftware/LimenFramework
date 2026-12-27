# ALimenFlashlight

 | |
 :--- | :--- |
 **Module** | `LimenTools` |
 **Header** | `#include "Actors/LimenFlashlight.h"` |
 **Inherits** | `ALimenTool` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenFlashlight` specializes the activatable tool base with a spotlight and cone-trace component. While active, the light is visible and the trace component is active; the trace volume is refreshed each actor tick from the spotlight's world location, rotation, outer cone angle, and attenuation radius.

The actor binds its `OnActorLitUpdate` Blueprint event to the cone component's collision-update delegate for play and removes that binding when play ends. It does not manage a battery. The trace component getter lets C++ callers access the detector, while the protected light and trace properties support subclass configuration.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Light` | `TObjectPtr<USpotLightComponent>` | Created as the `Light` default subobject; attached to the existing root or made the root | `EditDefaultsOnly, BlueprintGetter="GetLight"` | Spotlight whose visibility is controlled by tool activation and whose shape/dimensions provide the cone trace data. |
 `ConeTrace` | `TObjectPtr<ULimenConeTraceComponent>` | Created as the `ConeTrace` default subobject | `EditDefaultsOnly, BlueprintGetter="GetConeTraceComponent"` | Cone detector updated from the spotlight each tick and activated/deactivated with the tool. |

## Functions

### `ALimenFlashlight`
```cpp
ALimenFlashlight();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Enables ticking, creates the spotlight and cone-trace default subobjects, and checks both pointers. If the actor already has a root component, it attaches the light to that root; otherwise it makes the light the root component.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** Override of `ALimenTool::BeginPlay`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the tool's begin-play implementation, then binds `OnActorLitUpdate` to `ConeTrace->OnConeCollisionUpdate` with `AddDynamic`.

### `EndPlay`
```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** Override of `ALimenTool::EndPlay`.
* **Parameters:** `EndPlayReason` — reason supplied by the actor lifecycle.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass first, then removes this actor's dynamic binding from the cone collision-update delegate with `RemoveDynamic`.

### `Tick`
```cpp
virtual void Tick(float DeltaSeconds) override;
```
* **Specifiers:** Override of `AActor::Tick` through `ALimenTool`.
* **Parameters:** `DeltaSeconds` — frame delta, passed to the superclass.
* **Returns:** Nothing.
* **Behavior:** Calls `Super::Tick`, builds `FConeData` using the light's component location and rotation, twice its `OuterConeAngle`, and its `AttenuationRadius`, then supplies the result to `ConeTrace->SetConeData()`. The update is performed on each tick, regardless of activation state.

### `GetConeTraceComponent`
```cpp
ULimenConeTraceComponent* GetConeTraceComponent() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Flashlight")`
* **Parameters:** None.
* **Returns:** The cone-trace component pointer, or `nullptr` if its `TObjectPtr` is unset.
* **Behavior:** Returns `ConeTrace.Get()`; it does not change the component state.

### `GetLight`
```cpp
USpotLightComponent* GetLight() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable)`
* **Parameters:** None.
* **Returns:** The spotlight pointer, or `nullptr` if its `TObjectPtr` is unset.
* **Behavior:** Returns `Light.Get()`; this getter is also the Blueprint getter for the `Light` property.

### `ToolActivated`
```cpp
virtual void ToolActivated() override;
```
* **Specifiers:** Protected override of `ALimenTool::ToolActivated`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass hook, makes the spotlight visible without propagating visibility to children, and activates `ConeTrace` without resetting it.

### `ToolDeactivated`
```cpp
virtual void ToolDeactivated() override;
```
* **Specifiers:** Protected override of `ALimenTool::ToolDeactivated`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass hook, hides the spotlight without propagating visibility to children, and deactivates `ConeTrace`.

### `OnActorLitUpdate`
```cpp
void OnActorLitUpdate(AActor* Actor, const bool bIsInside);
```
* **Specifiers:** Protected `UFUNCTION(BlueprintImplementableEvent)`
* **Parameters:** `Actor` — actor reported by the cone collision update; `bIsInside` — whether the actor is reported inside the cone.
* **Returns:** Nothing.
* **Behavior:** Declares the Blueprint event bound to the cone collision-update delegate. Blueprint implementations receive the actor and inside/outside state; this class supplies no native event body.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnActorLitUpdate` | `OnActorLitUpdate(AActor* Actor, const bool bIsInside)` | `BeginPlay()` binds this Blueprint event to `ConeTrace->OnConeCollisionUpdate`; it is invoked by that component's collision-update notifications while the binding is active. The binding is removed during `EndPlay()`. |

## Lifecycle & Usage Notes

The components are default subobjects constructed with the actor. `BeginPlay()` establishes the delegate binding after the parent tool's begin-play logic; `EndPlay()` first lets the parent deactivate the tool, then removes the binding. The light and cone dimensions are copied into fresh cone data each tick. The default light and trace component pointers are assumed to remain valid by the tick and activation hooks.

```cpp
if (ALimenFlashlight* Flashlight = GetWorld()->SpawnActor<ALimenFlashlight>())
{
    Flashlight->ActivateTool();
    ULimenConeTraceComponent* Trace = Flashlight->GetConeTraceComponent();
}
```

## Related
* [Flashlight System](limen-tools-system-flashlight.md)
* [Flashlight Quick Start](limen-tools-quickstart-flashlight.md)
* [`ALimenTool` API](limen-tools-api-a-limen-tool.md)
* [Module Overview](limen-tools-overview.md)