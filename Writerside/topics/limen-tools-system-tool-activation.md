# Tool Activation

| |
:--- | :--- |
**Module** | `LimenTools` |
**Entry Point** | `ALimenTool` |
**Dependencies** | Public: `Core`, `CoreUObject`, `Engine`, `LimenInteraction`, `LimenAbilitySystem` |

## Overview & Problem Solved

Many held items are either on or off: a light, a scanner, a camera. `ALimenTool` gives them one shared state machine with a rule for when activation is allowed, two hooks for the item-specific behavior, and a delegate for everything that wants to react.

Derive from `ALimenTool` when an inventory item has a persistent on/off state. For an item that is only collected or consumed, derive from `ALimenItemBase` directly, as `ALimenBattery` does.

## Architecture & Key Components

Type | Role |
:--- | :--- |
`ALimenTool` | Inventory item actor that owns the active state, the activation functions, and the hooks. Blueprintable. |
`FToolActivationDelegate` | Dynamic multicast delegate with one `const bool bIsActive` parameter. Type of `OnToolActiveStateChanged`. |
[`ULimenAbilityComponent`](limen-ability-system-api-ulimen-ability-component.md) | Default subobject named `AbilityComponent`, with `bAutoActivate` set. |
`ALimenItemBase` | Base class from `LimenInteraction`. It makes the tool an inventory item. |

### State and configuration

Member | Access | Notes |
:--- | :--- | :--- |
`OnToolActiveStateChanged` | Public, `BlueprintAssignable` | Fires on each successful activation or deactivation. |
`bStartActive` | Protected, `EditDefaultsOnly`, `BlueprintReadOnly` | Default `false`. Activates the tool in `BeginPlay`. |
`AbilityComponent` | Protected, `EditDefaultsOnly`, `BlueprintReadOnly` | Where you configure abilities and attributes for a tool. |
`bIsActive` | Private, `SaveGame` | Default `false`. Read it with `IsActive()`. |

### Functions

Function | Behavior |
:--- | :--- |
`bool ActivateTool()` | Returns `false` if `CanActivate()` is `false`. Otherwise sets the state, calls `ToolActivated()`, broadcasts `true`, and returns `true`. |
`void DeactivateTool()` | Does nothing if inactive. Otherwise clears the state, calls `ToolDeactivated()`, and broadcasts `false`. |
`bool ToggleTool()` | Deactivates if active, otherwise tries to activate. Returns the resulting `IsActive()`. |
`virtual bool CanActivate() const` | Base returns `!IsActive()`. |
`bool IsActive() const` | Returns the current state. |
`virtual void Serialize(FArchive& Ar)` | Reapplies the active state after a SaveGame load on a tool that has begun play. See [Save and restore](#save-and-restore). |

None of these functions is a `UFUNCTION`. Blueprints can bind `OnToolActiveStateChanged`, but cannot call, query, or override the functions above unless your C++ subclass exposes them.

## Lifecycle & Data Flow

1. **Initialization:** The constructor enables actor ticking with an interval of `0`, sets both `bStartActive` and `bIsActive` to `false`, and creates the ability component. `ALimenTool` itself does not override `Tick`.
2. **Begin play:** `BeginPlay()` calls the parent first, then picks one path:
   * The tool is already active (activated or restored before play): it calls `ToolActivated()` again, without broadcasting and without consulting `CanActivate()`.
   * The tool is inactive and `bStartActive` is set: it calls `ActivateTool()`.
   * The tool is inactive and `bStartActive` is `false`, or activation is refused: it calls `ToolDeactivated()` directly, without broadcasting. This lets a subclass put its components into the off state.
3. **Runtime execution:**

```text
ActivateTool()   -> CanActivate() -> bIsActive = true  -> ToolActivated()   -> broadcast(true)
DeactivateTool() -> IsActive()    -> bIsActive = false -> ToolDeactivated() -> broadcast(false)
```

4. **Teardown:** `EndPlay()` calls `DeactivateTool()` before the parent implementation. An active tool therefore runs `ToolDeactivated()` and broadcasts `false` while ending play. The active state is cleared for every end-play reason, so capture save data before the tool ends play.

Because the state changes before the hook and the broadcast run, `IsActive()` already returns the new value inside `ToolActivated()`, `ToolDeactivated()`, and delegate handlers.

The start-active broadcast happens inside `ALimenTool::BeginPlay()`, after the parent `BeginPlay`. A native subclass must bind before calling `Super::BeginPlay()` to receive it.

### Save and restore

`bIsActive` is marked `SaveGame`. `ALimenTool::Serialize()` adds the behavior around it, so you do not have to reapply the hooks yourself. See [`FActorSaveData`](limen-save-system-api-f-actor-save-data.md) for how records are applied.

For a SaveGame load (`Ar.IsSaveGame() && Ar.IsLoading()`):

1. `bIsActive` is reset to `false` before the parent reads the archive. Delta serialization omits default values, so a record without the field means an inactive tool.
2. `Super::Serialize()` reads the properties.
3. If the tool has begun play, `ToolActivated()` or `ToolDeactivated()` runs to match the restored value, even when the value did not change.
4. `OnToolActiveStateChanged` broadcasts only if the value changed.

If the tool has not begun play, step 3 and 4 are skipped and `BeginPlay` applies the state without a broadcast.

Restored state | Applied after `BeginPlay` | Applied before `BeginPlay` |
:--- | :--- | :--- |
Active | Turned on. | Turned on by `BeginPlay`. |
Inactive, `bStartActive` `false` | Turned off. | Turned off by `BeginPlay`. |
Inactive, `bStartActive` `true` | Turned off. | **Turned on:** `BeginPlay` calls `ActivateTool()`. |

A restore writes the state directly and does not call `CanActivate()`. If activation depends on a condition that may no longer hold, check it after loading and call `DeactivateTool()`.

<!-- BUG: a saved inactive state applied before BeginPlay is overridden when bStartActive is true, because ALimenTool::BeginPlay cannot distinguish it from a new tool and calls ActivateTool() -->

## Decoupling & Extension Points

* **`CanActivate()`:** Add conditions such as charge, ownership, or cooldown. Keep the parent check (`Super::CanActivate() && ...`), or a second `ActivateTool()` call runs the hook and broadcasts again.
* **`ToolActivated()` / `ToolDeactivated()`:** Add the item behavior. Call `Super` in both. Both must be safe to repeat: `BeginPlay` and SaveGame restores can run either hook without a change of state.
* **`OnToolActiveStateChanged`:** Drive UI, audio, or animation without subclassing.
* **`AbilityComponent`:** Set `AbilityClasses` and `AttributeClasses` on a Blueprint subclass. No code in this module adds, reads, or activates anything on the component.
* **Equipment slots:** `ALimenTool` is not a slot item. To put a tool into a `ULimenSlotInventoryComponent` slot, also implement `ILimenSlotInventoryItem` (`CompatibleSlots()` and `DefaultSlot()`) in your subclass, as the assessment test fixture does.
* **World interaction:** `ALimenTool` creates no scene or interaction component. To make a tool targetable, add one in your subclass. The assessment test uses a `ULimenInteractableComponent` as the root.

## Limitations & Edge Cases

* **No scene root.** Neither `ALimenTool` nor its constructor creates a scene component. A native subclass without one has no meaningful world location.
* **No replication logic.** The class declares no replicated property and no RPC. `bIsActive` is not synchronized; send client requests to the server and replicate the result yourself.
* **`CanActivate()` is checked only by `ActivateTool()`.** If a condition stops being true, the tool stays active until something calls `DeactivateTool()`. Restores and the reapplication in `BeginPlay` skip the check.
* **Activation before play** is allowed. The hook and the broadcast run at once, and `BeginPlay` runs the hook a second time.
* **Streaming out turns the tool off.** If the actor begins play again, only `bStartActive` can reactivate it.
* **Ability component authority.** The component creates its abilities and attributes only on the authority in a game world. Tool activation itself has no authority check.
* **Ticking is on by default.** Subclasses that do not need it can set `PrimaryActorTick.bCanEverTick = false`.

<!-- TODO: verify whether ALimenItemBase enables actor replication; its source is outside this module -->

## Related

* [Quick Start: Tool Activation](limen-tools-quickstart-tool-activation.md)
* [Flashlight](limen-tools-system-flashlight.md)
* [Module Overview](limen-tools-overview.md)
