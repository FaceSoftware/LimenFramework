# LimenInteraction Module

 | |
 :--- | :--- |
 **Plugin** | `LimenInteraction` (version 1.0, beta and experimental, engine 5.3) |
 **Module** | `LimenInteraction` |
 **Type** | `Runtime` |
 **Loading Phase** | `Default` |

## Overview

`LimenInteraction` is the base module of the Limen Interaction plugin. It covers how a pawn finds and uses things in the world, and what happens to the items it takes: interaction detection, interactable targets, item actors, three kinds of inventory and a held-item reference.

The module has no subsystems or project settings. Everything is added as actor components, actor base classes, data assets and widgets. It logs to the `LogLimenInteraction` category.

## Dependencies

Kind | Entries |
:--- | :--- |
Plugin (`.uplugin`) | `LimenCore`, `Niagara` |
Public modules | `Core`, `LimenCore`, `LimenSaveSystem`, `GameplayTags` |
Private modules | `CoreUObject`, `Engine`, `Slate`, `SlateCore`, `UMG`, `InputCore`, `NetCore`, `LimenWidgets`, `LimenSaveSystem` |

`LimenSaveSystem` is listed in both the public and private lists of `LimenInteraction.Build.cs`.

`Niagara` is enabled by the plugin but is not a dependency of this module.

Some public headers include types from private dependencies (`NetCore` fast arrays, `UMG` and `LimenWidgets` widgets), so consumers that include those headers must list the modules themselves.

<!-- TODO: verify which plugin provides LimenWidgets and that it is reachable through the plugin dependencies declared in LimenInteraction.uplugin. -->

## Systems

System | Purpose | Entry point | Quick Start |
:--- | :--- | :--- | :--- |
[Interaction Detection](limen-interaction-system-interaction-detection.md) | Line-trace, proximity or physics detectors choose a target, send hover notifications and run one interaction session at a time. | `ULimenInteractionComponent` | [Setup](limen-interaction-quickstart-interaction-detection.md) |
[Interactables](limen-interaction-system-interactables.md) | Make actors targetable, report hover, start and stop, and provide prompts and cinematic close-ups. | `ULimenInteractableComponent`, `ALimenInteractable` | [Setup](limen-interaction-quickstart-interactables.md) |
[Items and Item Actions](limen-interaction-system-items.md) | Item metadata and tags, pickup and drop state, per-item actions and item widgets. | `ALimenItemBase` | [Setup](limen-interaction-quickstart-items.md) |
[Inventory](limen-interaction-system-inventory.md) | Replicated list of item actors, grouped by class with an optional unit limit. | `ULimenInventoryComponent` | [Setup](limen-interaction-quickstart-inventory.md) |
[Slot Inventory](limen-interaction-system-slot-inventory.md) | One item per named slot, validated against item and slot compatibility. | `ULimenSlotInventoryComponent` | [Setup](limen-interaction-quickstart-slot-inventory.md) |
[Grid Inventory](limen-interaction-system-grid-inventory.md) | Spatial grid with rotation, per-class stacking and drag-and-drop UI. | `ULimenGridInventoryComponent` | [Setup](limen-interaction-quickstart-grid-inventory.md) |
[Item Holding](limen-interaction-system-item-holding.md) | Replicated "currently held actor" with old and new change notifications. | `ULimenHoldComponent` | [Setup](limen-interaction-quickstart-item-holding.md) |

## How the Systems Fit Together

1. A **detector** on the pawn targets an **interactable** and starts a session.
2. The interactable's owner reacts. For an **item**, your code calls `PickUp`.
3. Your code stores the item in an **inventory**, **slot inventory** or **grid inventory**.
4. Optionally, a **hold component** records which item is in hand.

Steps 2 to 4 are not automatic. The inventories and the hold component do not pick up, attach, show or drop item actors for you; your code does.

## Networking at a Glance

System | Replication | Mutation path |
:--- | :--- | :--- |
Interaction Detection | Target and parameters to the owner | Built-in server RPCs |
Interactables | Interaction state to all | Driven by the detector |
Items | Pickup state and action list | Authority only |
Inventory | Membership to all | No RPCs; call on the server |
Slot Inventory | Slots to all | Authority enforced; no RPCs |
Grid Inventory | Layout from server to clients | No RPCs or authority checks; change it on the server (client widget drags stay local) |
Item Holding | Held actor to all | Built-in server RPCs |

## Public Types

API references document every public class, struct, interface, and the grid-cell highlight enum declared by this module.

Header folder | API references |
:--- | :--- |
`Components/Interaction/` | [ULimenInteractionComponent](limen-interaction-api-ulimen-interaction-component.md), [ULimenLineTraceInteractionComponent](limen-interaction-api-ulimen-line-trace-interaction-component.md), [ULimenPhysicsInteractionComponent](limen-interaction-api-ulimen-physics-interaction-component.md), [ULimenProximityInteractionComponent](limen-interaction-api-ulimen-proximity-interaction-component.md), [FRepInteractionParams](limen-interaction-api-frep-interaction-params.md), [FRepInteractionUpdateData](limen-interaction-api-frep-interaction-update-data.md) |
`Components/Interactable/` | [ULimenInteractableComponent](limen-interaction-api-ulimen-interactable-component.md), [ULimenCinematicInteractableComponent](limen-interaction-api-ulimen-cinematic-interactable-component.md), [ULimenInteractablePromptComponent](limen-interaction-api-ulimen-interactable-prompt-component.md), [FInteractionParams](limen-interaction-api-finteraction-params.md) |
`Components/` | [ULimenInventoryComponent](limen-interaction-api-ulimen-inventory-component.md), [ULimenSlotInventoryComponent](limen-interaction-api-ulimen-slot-inventory-component.md), [ULimenGridInventoryComponent](limen-interaction-api-ulimen-grid-inventory-component.md), [ULimenHoldComponent](limen-interaction-api-ulimen-hold-component.md), [FItemRegistry](limen-interaction-api-fitem-registry.md), [FLimenInventorySlot](limen-interaction-api-flimen-inventory-slot.md), [FGridInventoryCell](limen-interaction-api-fgrid-inventory-cell.md), [FInventoryCellUpdate](limen-interaction-api-finventory-cell-update.md), [FLimenItemHoldComponent_ReplicatedData](limen-interaction-api-flimen-item-hold-component-replicated-data.md) |
`Components/` replicated data | [FLimenReplicatedInventoryItem](limen-interaction-api-flimen-replicated-inventory-item.md), [FLimenReplicatedInventoryArray](limen-interaction-api-flimen-replicated-inventory-array.md), [FLimenReplicatedInventorySlot](limen-interaction-api-flimen-replicated-inventory-slot.md), [FLimenReplicatedInventorySlotsArray](limen-interaction-api-flimen-replicated-inventory-slots-array.md), [FLimenReplicatedGridInventoryItem](limen-interaction-api-flimen-replicated-grid-inventory-item.md), [FLimenReplicatedGridInventoryArray](limen-interaction-api-flimen-replicated-grid-inventory-array.md) |
`DataAssets/` | [ULimenGridItemDatabase](limen-interaction-api-ulimen-grid-item-database.md), [FGridItemDefinition](limen-interaction-api-fgrid-item-definition.md) |
`Interactables/` | [ALimenInteractable](limen-interaction-api-alimen-interactable.md) |
`Interfaces/` | [ILimenInventory](limen-interaction-api-ilimen-inventory.md), [ILimenInventoryItem](limen-interaction-api-ilimen-inventory-item.md), [ILimenSlotInventoryItem](limen-interaction-api-ilimen-slot-inventory-item.md), [ILimenHoldableItem](limen-interaction-api-ilimen-holdable-item.md) |
`ItemActions/` | [ULimenItemAction](limen-interaction-api-ulimen-item-action.md) |
`Items/` | [ALimenItemBase](limen-interaction-api-alimen-item-base.md), [FLimenItemBase_PickUpState](limen-interaction-api-flimen-item-base-pick-up-state.md), [FReplicatedItemAction](limen-interaction-api-freplicated-item-action.md), [FReplicatedItemActionList](limen-interaction-api-freplicated-item-action-list.md) |
`Widgets/` | [ULimenInventoryWidget](limen-interaction-api-ulimen-inventory-widget.md), [ULimenItemWidget](limen-interaction-api-ulimen-item-widget.md), [ULimenItemSelectionWidget](limen-interaction-api-ulimen-item-selection-widget.md), [ULimenGridInventoryWidget](limen-interaction-api-ulimen-grid-inventory-widget.md), [ULimenGridCellWidget](limen-interaction-api-ulimen-grid-cell-widget.md), [ULimenGridItemWidget](limen-interaction-api-ulimen-grid-item-widget.md), [ULimenDragDropDecoratorWidget](limen-interaction-api-ulimen-drag-drop-decorator-widget.md), [SLimenGridInventory](limen-interaction-api-slimen-grid-inventory.md), [SLimenGridItem](limen-interaction-api-slimen-grid-item.md), [SLimenGridCell](limen-interaction-api-slimen-grid-cell.md), [FGridEntryDragDropOperation](limen-interaction-api-fgrid-entry-drag-drop-operation.md), [FItemGridCellWidgetData](limen-interaction-api-fitem-grid-cell-widget-data.md), [FDragDropOperationData](limen-interaction-api-fdrag-drop-operation-data.md), [EGridCellHighlightCase](limen-interaction-api-egrid-cell-highlight-case.md) |
Root | [FLimenInteractionModule](limen-interaction-api-flimen-interaction-module.md) (empty startup and shutdown) |

## Automation Tests

The module's `Private/Tests` folder contains automation tests under these prefixes:

Prefix | Coverage |
:--- | :--- |
`Limen.Interaction.*` | Detection, inventory, slot and grid boundary cases |
`LimenPerformance.Interaction.*` | Detection, inventory and grid scaling |
`LimenIntegration.Network.Inventory.*` | Multi-process inventory replication (server and client sides) |
`LimenIntegration.Network.Performance.Inventory.*` | Inventory replication performance |
`LimenIntegration.Network.Stress.Inventory.*` | High-volume inventory replication |

## Related

* [Limen Interaction Plugin](limen-interaction-overview.md)
