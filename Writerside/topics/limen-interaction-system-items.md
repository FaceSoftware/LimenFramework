# Items and Item Actions

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Entry Point** | `ALimenItemBase` |
 **Dependencies** | `LimenCore` (`ULimenReplicatedUObject`), `LimenSaveSystem` (inherited save interface), `GameplayTags` (public); `Engine`, `NetCore`, `UMG`, `LimenWidgets` (private) |

## Overview & Problem Solved

An item is an actor that can be interacted with in the world and stored in an inventory. This system supplies the common item data (name, description, image, quantity, Gameplay Tags), a pickup/drop state, per-item action objects such as "Use" or "Inspect", and base widgets to present them.

It builds on [Interactables](limen-interaction-system-interactables.md) and feeds the three inventory systems: [Inventory](limen-interaction-system-inventory.md), [Slot Inventory](limen-interaction-system-slot-inventory.md) and [Grid Inventory](limen-interaction-system-grid-inventory.md).

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ILimenInventoryItem`](limen-interaction-api-ilimen-inventory-item.md) | Contract every inventory accepts: metadata, tags, meshes, actions, `PickUp` and `Drop`. |
 [`ALimenItemBase`](limen-interaction-api-alimen-item-base.md) | Abstract `ALimenInteractable` implementation of the contract, with replicated pickup state and actions. |
 [`ULimenItemAction`](limen-interaction-api-ulimen-item-action.md) | Abstract action object bound to one item. |
 [`ULimenItemWidget`](limen-interaction-api-ulimen-item-widget.md) | Base widget that displays one bound item. |
 [`ULimenItemSelectionWidget`](limen-interaction-api-ulimen-item-selection-widget.md) | Menu widget that lists item classes and reports a selection. |
 [`FLimenItemBase_PickUpState`](limen-interaction-api-flimen-item-base-pick-up-state.md) | Replicated controller, pawn and dropped flag. |
 [`FReplicatedItemActionList`](limen-interaction-api-freplicated-item-action-list.md) | Fast array of [`FReplicatedItemAction`](limen-interaction-api-freplicated-item-action.md) entries holding the item's action instances. |

### Item data

Property | Default | Editable | Replicated |
:--- | :--- | :--- | :--- |
`ItemQuantity` | `1` | Instance and defaults (editor minimum `1`) | No |
`DisplayName`, `Description`, `ItemImage` | Empty | Instance and defaults | No |
`ItemTags` | Empty | Defaults only | No |
`ItemActionsClass` | Empty | Defaults only | No (the created actions are listed separately) |
`ItemWidgetClass` | None | Instance and defaults | No |

The module declares two example native tags in `Limen::Interaction::ItemTags`: `Hold` (`Limen.Item.Hold`) and `Discard` (`Limen.Item.Discard`). No code in the module checks them; your game decides what they mean.

## Lifecycle & Data Flow

### Initialization

1. The constructor sets the quantity to 1.
2. `PostInitializeComponents` binds the `ULimenInteractableComponent`s present on the actor at that moment (inherited from `ALimenInteractable`). On the authority it then creates one action per `ItemActionsClass` entry, outered to the item, calls `SetupAction(this)` and adds it to the replicated list. A null entry triggers an `ensure` and is skipped.
3. `PickUpState` and `ReplicatedItemActions` are registered as push-based replicated properties.

### Interaction and pickup

`ALimenItemBase::Interact` and `InteractionStopped` only call `Super`, which updates the inherited "was interacted" and "being interacted" flags. **Interacting with an item does not pick it up.** Your subclass (override `Interact`) or game code (bind the inherited `OnInteract` delegate) calls `PickUp`.

If an item's interactable component is flagged as a proxy (`bUsedAsProxyInteractable`), the [detection component](limen-interaction-system-interaction-detection.md) spawns a copy of the item, using the original as template, hides the original, disables its collision and interacts with the copy. Your `Interact` then runs on the copy.

`PickUp(Controller, Pawn)` (authority only, asserts otherwise):

1. Stores the context with `bIsDropped = false` and marks it dirty.
2. Calls `PickedUp`, which deactivates every interactable component.
3. Broadcasts `OnPickedUp`.

`Drop(Controller, Pawn)` is the mirror image: `bIsDropped = true`, `Dropped` reactivates the components, then `OnDropped` is broadcast.

Neither call hides, moves, attaches or destroys the actor, and neither touches an inventory. Clients repeat `PickedUp` / `Dropped` and the delegate from `OnRep_PickUpState`, which only reflects the latest replicated state: a pickup and drop combined into one network update is seen as a drop only. The controller and pawn passed on a client can be null if those actors are not replicated to that client.

`IsDropped()` returns the flag from the last `PickUp` or `Drop`. A freshly placed item returns `false`.

### Item actions

Member | Behaviour |
:--- | :--- |
`SetupAction(Item)` | Asserts that `Item` is not null and stores it as a weak pointer. Virtual; the item calls it on the authority only. |
`ActivateAction(Controller, Pawn)` | Empty; override it. |
`DeactivateAction(Controller, Pawn)` | Empty; override it. |
`CanPerformAction()` | Returns `true`; override to gate. |
`GetDisplayName()` / `GetDescription()` | Return the authored texts, which default to `DefaultActionDisplayName` / `DefaultActionDescription`. |
`GetBoundItem()` | Returns the stored item. If none is stored (as on a client, where `SetupAction` does not run), returns the first `ALimenItemBase` in the object's outer chain (`GetTypedOuter`). Template variants `GetBoundItem<T>()` / `GetBoundItemChecked<T>()` cast it. |

`ActivateAction`, `DeactivateAction`, `CanPerformAction`, the two text getters and the non-template `GetBoundItem` are `BlueprintCallable`; none is a `BlueprintNativeEvent`, so behaviour can only be overridden in C++. `SetupAction` is C++ only. Nothing in the module calls `ActivateAction` or checks `CanPerformAction`; your UI or input code does. The module adds no RPC for actions, so route client requests to the server yourself.

### Widgets

* `ALimenItemBase::GetItemWidget()` lazily creates `ItemWidgetClass` named `<ItemName>_Widget`, calls `BindItem` and caches a weak pointer. If nothing else references the widget (for example, the viewport), it can be garbage collected and recreated later. `SetItemWidgetClass` does not discard an already cached widget.
* `ULimenItemWidget` starts with `HitTestInvisible` as its visible state and `Collapsed` as its hidden state.
* `ItemBound` is a protected C++ virtual with an empty default body. `BindItem` calls it immediately if the widget is already constructed. Otherwise the first `NativeConstruct` calls it with the current bound item, which is null if nothing was bound yet, so overrides must accept null.
* `ULimenItemSelectionWidget::SetAvailableItemOptions` stores the classes and calls the Blueprint event `AvailableItemsUpdated`. `NotifyItemSelected(Item)` broadcasts `OnItemSelected`.

### Teardown

The item classes add no teardown logic. Destroying an item broadcasts neither `OnDropped` nor any action callback, and `DeactivateAction` is never called automatically. The actions are held by the replicated list; the back-references from actions and widgets to the item, and the item's cached widget, are weak pointers. Removing a destroyed item from an inventory is the responsibility of your code.

## Decoupling & Extension Points

* Implement `ILimenInventoryItem` directly in C++ for items that cannot derive from `ALimenItemBase`. Such items must report a quantity of 1 to be accepted by the list inventory.
* Override `GetStaticMesh()` or `GetSkeletalMesh()`; both return `nullptr` in the base. `GetMesh()` returns the static mesh first, then the skeletal mesh.
* Override `Interact` to call `PickUp`, and `PickedUp` / `Dropped` to hide or show visuals. Call `Super` to keep the interactable toggling.
* The inherited `GetInteractableComponents<T>()` returns only the components that are a `T`; it contains no null entries.
* Query behaviour with `HasGameplayTag`, which accepts an `FGameplayTag` or `FNativeGameplayTag` and matches parent tags through `HasTag`.
* Subclass `ULimenItemAction` for each verb.

## Limitations & Edge Cases

* **`SetupAction` does not run on clients.** `BoundItem` is not replicated. `GetBoundItem()` still works there through the outer-chain fallback, provided the client-side action instance is outered to its item, but state initialized in a `SetupAction` override is missing on clients.
* **Action object replication.** `ALimenItemBase` replicates the action list but does not itself register the actions as replicated subobjects.
  <!-- TODO: verify whether ULimenReplicatedUObject (LimenCore) registers itself; otherwise GetItemActions() returns null entries on clients. -->
* **Cloned items.** The list inventory clones stacked items using the original actor as spawn template.
  <!-- TODO: verify whether clones inherit the template's ReplicatedItemActions entries in addition to their own newly created actions. -->
* **`ItemQuantity` is not replicated** and `SetItemQuantity` does not clamp.
* **`ItemBound` is C++ only.** A Blueprint derived directly from `ULimenItemWidget` gets no notification when an item is bound.
* **Rebinding an unconstructed widget can be missed.** Once `ItemBound` has run, `NativeConstruct` never calls it again. If `BindItem` is given a new item while the widget is not constructed (for example after it was removed from the screen and released), `ItemBound` is not called for that item, neither then nor on the next construction.
  <!-- BUG: ULimenItemWidget::BindItem does not reset bHasRunBoundLogic when unconstructed, so a later NativeConstruct skips ItemBound for the new item. -->
* The `ILimenInventoryItem` UInterface wrapper is declared without `LIMENINTERACTION_API`.
  <!-- TODO: verify that Implements<ULimenInventoryItem>() / Cast<ILimenInventoryItem> link from other modules. -->

## Related

* [Quick Start: Items and Item Actions](limen-interaction-quickstart-items.md)
* [Module Overview](limen-interaction-module-overview.md)
