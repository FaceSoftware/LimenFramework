# LimenTools

| |
:--- | :--- |
**Plugin** | `LimenInteraction` |
**Module** | `LimenTools` |
**Type** | `Runtime` |
**Loading Phase** | `Default` |
**Public Dependencies** | `Core`, `CoreUObject`, `Engine`, `LimenInteraction`, `LimenAbilitySystem` |
**Private Dependencies** | `Slate`, `SlateCore`, `LimenCore`, `LimenStorage`, `LimenSaveSystem` |

## Overview

`LimenTools` provides inventory items that the player can use: an activatable tool base class, a flashlight built on it, and a drainable battery. The tool and the battery both derive from `ALimenItemBase` (from `LimenInteraction`), so they work with the Limen inventory.

The module registers no subsystem. Everything starts from the actors you spawn or place. `FLimenToolsModule::StartupModule()` and `ShutdownModule()` are empty.

The `LimenInteraction` plugin declares dependencies on the `LimenCore` and `Niagara` plugins. The plugin descriptor names engine association `5.3` and marks the plugin as beta and experimental.

> The flashlight and the battery are not connected. No tool in this module holds, drains, or checks a battery. Your game code must do that; the [Battery Quick Start](limen-tools-quickstart-battery.md) shows one way.
>
{style="warning"}

## Systems

System | Purpose | Guides |
:--- | :--- | :--- |
Tool Activation | The active/inactive state of a tool, its hooks, its delegate, and its ability component. | [Architecture](limen-tools-system-tool-activation.md), [Quick Start](limen-tools-quickstart-tool-activation.md) |
Flashlight | A tool that shows a spotlight and reports actors entering and leaving its cone. | [Architecture](limen-tools-system-flashlight.md), [Quick Start](limen-tools-quickstart-flashlight.md) |
Battery | An inventory item that stores a charge which game code can drain. | [Architecture](limen-tools-system-battery.md), [Quick Start](limen-tools-quickstart-battery.md) |

The flashlight depends on tool activation. The battery depends on neither.

## Persistence

Both stateful actors override `Serialize()` and act only on SaveGame archives:

Actor | Persisted value | On restore |
:--- | :--- | :--- |
`ALimenTool` | Active state | A tool that has begun play runs its activation hook and broadcasts if the state changed. Otherwise `BeginPlay` applies the state. |
`ALimenBattery` | Current charge, including `0` | The charge is applied to the capacity attribute, also when the record is loaded before construction. |

One case loses state: see [restoring before `BeginPlay`](limen-tools-system-tool-activation.md#save-and-restore).

## Public Types

Type | Header | System |
:--- | :--- | :--- |
[`ALimenTool`](limen-tools-api-a-limen-tool.md) | `Actors/LimenTool.h` | Tool Activation |
`FToolActivationDelegate` (documented on [`ALimenTool`](limen-tools-api-a-limen-tool.md)) | `Actors/LimenTool.h` | Tool Activation |
`FBatteryChanged` | `Actors/LimenTool.h` | Declared only. No class in the module has a member of this type. |
[`ALimenFlashlight`](limen-tools-api-a-limen-flashlight.md) | `Actors/LimenFlashlight.h` | Flashlight |
[`ALimenBattery`](limen-tools-api-a-limen-battery.md) | `Actors/LimenBattery.h` | Battery |
[`ULimenBatteryAttribute`](limen-tools-api-u-limen-battery-attribute.md) | `Attributes/LimenBatteryAttribute.h` | Battery |
[`FLimenToolsModule`](limen-tools-api-f-limen-tools-module.md) | `LimenTools.h` | Module startup and shutdown |

## Using the Module

Add `LimenTools` to your `.Build.cs`. What else you need depends on the types you use:

```csharp
PublicDependencyModuleNames.AddRange(new string[]
{
    "Core", "CoreUObject", "Engine", "LimenTools",
    "LimenCore",          // to call ULimenConeTraceComponent functions (Flashlight)
    "LimenAbilitySystem", // to call functions of the battery's capacity attribute
    "LimenSaveSystem"     // to capture and apply FActorSaveData records
});
```

`LimenCore` and `LimenSaveSystem` are private dependencies of `LimenTools`, so they do not reach your module through it. `LimenAbilitySystem` is a public dependency; list it as well when you call its functions directly.

## Automation Tests

The tests in `Private/Tests` are compiled when `WITH_DEV_AUTOMATION_TESTS` is set. Run them from the Automation window, or with `Automation RunTests <name>`.

Test | Covers |
:--- | :--- |
`Limen.Tools.Flashlight.StartActiveAndTeardown` | Start-active behavior, transitions, delegate count, and teardown. |
`Limen.Tools.Flashlight.StartInactive` | Inactive start and activation by toggling. |
`Limen.Tools.Flashlight.ActivateBeforePlay` | Activation before `BeginPlay` with either `bStartActive` value. |
`Limen.Tools.Flashlight.SaveRestoreAppliesState` | Restoring active and inactive records, before and after `BeginPlay`. |
`Limen.Tools.Battery.DrainAndRechargeBoundaries` | Drain, clamping, and opt-in recharge. |
`Limen.Tools.Battery.SavePredicatesFollowItemRules` | Save and load predicates match `ALimenItemBase`. |
`Limen.Tools.Battery.ChargeSurvivesSaveRestore` | Partial, empty, pre-construction, and charge-less records. |
`Limen.Interaction.Inventory.SpecificItemRemoval` | Removing an exact item instance from the inventory. |
`Limen.Interaction.Inventory.MembershipWithoutRegistry` | Inventory membership before any item of a class is added. |
`Limen.Interaction.Inventory.CountedRemovalBookkeeping` | Events and empty state for counted removal. |
`Limen.Interaction.Inventory.CountedRemovalBoundaries` | Extreme request counts for counted removal. |
`Limen.Interaction.Inventory.AuthorityReplicationLifecycle` | Replicated inventory entries on the authority. |
`Limen.Interaction.Gameplay.InteractInventoryEquipUseSaveRestore` | Interaction, pickup, equip, activation, save, and restore of a tool. |

The `Limen.Interaction.*` tests exercise `LimenInteraction` types, using this module's actors as items. They are listed here because they live in this module.

<!-- TODO: verify the engine version. The tests use EAutomationTestFlags_ApplicationContextMask, which appears to need UE 5.5 or later, while LimenInteraction.uplugin names 5.3 -->
