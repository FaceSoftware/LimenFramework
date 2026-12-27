# ALimenTool

 | |
 :--- | :--- |
 **Module** | `LimenTools` |
 **Header** | `#include "Actors/LimenTool.h"` |
 **Inherits** | `ALimenItemBase` |
 **Reflection** | `UCLASS(Blueprintable, BlueprintType)` |

## Purpose & Role

`ALimenTool` is the base inventory actor for tools with an active/inactive state and an ability component. Subclasses implement their concrete effect by overriding `ToolActivated()` and `ToolDeactivated()`; the base class owns the transition rules and exposes the state-change delegate for observers. `ALimenFlashlight` is one such specialization.

Activation is gated through the virtual `CanActivate()` hook. The base implementation permits activation only while inactive, and a successful transition sets state before calling the activation hook and broadcasting. Deactivation is a no-op while already inactive. This class does not itself select, consume, or validate a battery; the `FBatteryChanged` delegate is declared in the same header but is not used by a member or broadcast in this module.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnToolActiveStateChanged` | `FToolActivationDelegate` | No binding | `UPROPERTY(BlueprintAssignable)` | Multicast event broadcasting the resulting active state after successful activation or an actual deactivation. |
 `AbilityComponent` | `TObjectPtr<ULimenAbilityComponent>` | Created as the `AbilityComponent` default subobject; `bAutoActivate` is set to `true` | `EditDefaultsOnly, BlueprintReadOnly, Category="Limen"` | Ability component owned by the tool. The base class creates/configures it but does not otherwise use it in the state transition methods. |
 `bStartActive` | `bool` | `false` | `EditDefaultsOnly, BlueprintReadOnly, Category="Limen"` | When no active state was already restored, controls whether `BeginPlay()` attempts activation. If false, `ToolDeactivated()` is called during startup instead. |
 `bIsActive` | `bool` | `false` | `UPROPERTY(SaveGame)` | Private current-state flag persisted by SaveGame archives. State transitions update it before invoking hooks and broadcasting. |

## Functions

### `ALimenTool`
```cpp
ALimenTool();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Enables actor ticking with a zero tick interval, initializes `bStartActive` and `bIsActive` to `false`, creates the `AbilityComponent` default subobject, and sets its `bAutoActivate` flag to `true`.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** Override of `ALimenItemBase::BeginPlay`.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the superclass. If the tool is already active (for example, restored before play), reapplies `ToolActivated()` without broadcasting. Otherwise, when `bStartActive` is true it attempts `ActivateTool()`; if start-active is disabled or activation fails, it calls `ToolDeactivated()` to apply inactive behavior. That fallback does not broadcast a state change.

### `EndPlay`
```cpp
virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
```
* **Specifiers:** Override of `ALimenItemBase::EndPlay`.
* **Parameters:** `EndPlayReason` — reason supplied by the actor lifecycle.
* **Returns:** Nothing.
* **Behavior:** Calls `DeactivateTool()` before the superclass implementation. If already inactive, deactivation does nothing; if active, its hook and state-change broadcast occur before superclass teardown.

### `Serialize`
```cpp
virtual void Serialize(FArchive& Ar) override;
```
* **Specifiers:** Override of `AActor::Serialize` through `ALimenItemBase`.
* **Parameters:** `Ar` — archive used to serialize the actor; state restoration logic runs only for a SaveGame archive being loaded.
* **Returns:** Nothing.
* **Behavior:** Saves the pre-serialization active flag, and on SaveGame loading first sets the state to inactive so omitted delta-serialized values restore as inactive. Calls the superclass to serialize the actor. A restore performed before `BeginPlay()` is deferred to `BeginPlay()`. For a restore after play has begun, reapplies `ToolActivated()` or `ToolDeactivated()` for the restored state and broadcasts only if that state differs from the pre-load value.

### `ActivateTool`
```cpp
bool ActivateTool();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `false` when `CanActivate()` rejects activation; otherwise `true`.
* **Behavior:** On rejection, leaves state and delegates unchanged. On success, sets `bIsActive` to `true`, calls `ToolActivated()`, then broadcasts `true` on `OnToolActiveStateChanged`.

### `DeactivateTool`
```cpp
void DeactivateTool();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Returns immediately if inactive. Otherwise sets `bIsActive` to `false`, calls `ToolDeactivated()`, then broadcasts `false` on `OnToolActiveStateChanged`.

### `ToggleTool`
```cpp
bool ToggleTool();
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** The resulting value of `IsActive()`.
* **Behavior:** Calls `DeactivateTool()` if active and `ActivateTool()` if inactive, then reports the resulting state. If activation is rejected, the returned state remains false.

### `CanActivate`
```cpp
virtual bool CanActivate() const;
```
* **Specifiers:** `C++ only`; virtual extension point.
* **Parameters:** None.
* **Returns:** In the base implementation, `true` only when the tool is currently inactive.
* **Behavior:** The base implementation returns `!IsActive()`. Override it to add subclass-specific activation conditions; `ActivateTool()` consults it before changing state.

### `IsActive`
```cpp
bool IsActive() const;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** The current `bIsActive` value.
* **Behavior:** Reads the state flag without changing it.

### `ToolActivated`
```cpp
virtual void ToolActivated();
```
* **Specifiers:** Protected C++ virtual hook.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty in the base class. Called after a successful activation has set `bIsActive` to true and before the true-state delegate broadcast.

### `ToolDeactivated`
```cpp
virtual void ToolDeactivated();
```
* **Specifiers:** Protected C++ virtual hook.
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty in the base class. Called after an actual deactivation sets `bIsActive` to false and before the false-state delegate broadcast; also called during `BeginPlay()` when startup activation is not performed or fails.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `FToolActivationDelegate` / `OnToolActiveStateChanged` | `FToolActivationDelegate(const bool bIsActive)` | After `ToolActivated()` on a successful activation (`true`) and after `ToolDeactivated()` on an active-to-inactive transition (`false`). It is not broadcast for rejected activation, inactive deactivation, or the inactive startup fallback. |

`FBatteryChanged` is also declared in this header as `FBatteryChanged(const double BatteryPercentage)`, but no class member uses it and no implementation in this module broadcasts it.

## Lifecycle & Usage Notes

The base actor starts inactive. At `BeginPlay()`, a state already restored or activated is reapplied through `ToolActivated()` without a second event; otherwise, start-active behavior is attempted only when `bStartActive` is true, and inactive behavior is applied if activation is not attempted or is rejected. SaveGame restoration before play is applied by `BeginPlay()`; restoration after play reapplies the effect immediately and broadcasts only when the active state changed. `EndPlay()` deactivates before parent teardown. Bind to `OnToolActiveStateChanged` if observing runtime transitions, and override the protected hooks for the actual tool effect. `CanActivate()` is the base class's activation gate and can be overridden.

If an inactive state is restored before `BeginPlay()`, the default `false` value may be omitted from a delta archive. When `bStartActive` is true, `BeginPlay()` then activates the tool instead of preserving that restored inactive state.

<!-- BUG: A pre-BeginPlay restore of an inactive tool can be overridden by bStartActive, losing the saved inactive state. -->

```cpp
if (ALimenTool* Tool = GetWorld()->SpawnActor<ALimenTool>())
{
    const bool bActivated = Tool->ActivateTool();
    const bool bCurrentlyActive = Tool->IsActive();
}
```

The actor has ticking enabled in its constructor, although this base implementation provides no tick override or tick work of its own.

## Related
* [Tool Activation System](limen-tools-system-tool-activation.md)
* [Tool Activation Quick Start](limen-tools-quickstart-tool-activation.md)
* [`ALimenFlashlight` API](limen-tools-api-a-limen-flashlight.md)
* [Module Overview](limen-tools-overview.md)