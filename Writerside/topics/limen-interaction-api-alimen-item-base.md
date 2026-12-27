# ALimenItemBase

 | |
 :--- | :--- |
 **Module** | `LimenInteraction` |
 **Header** | `#include "Items/LimenItemBase.h"` |
 **Inherits** | `ALimenInteractable`, `ILimenInventoryItem` |
 **Reflection** | `UCLASS(Abstract, Blueprintable, BlueprintType)` |

## Purpose & Role

Abstract interactable actor implementing the inventory-item contract. It provides replicated pickup/drop state and item actions, metadata for inventory UI, gameplay tags, quantity normalization hooks, and a lazily created item widget. The base mesh accessors return null for both mesh types, so concrete item actors must override them to expose meshes. Picking up deactivates attached interactable components; dropping reactivates them.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnPickedUp` | `FDropStateChange` | Empty | `BlueprintAssignable` | Dynamic event broadcast when pickup is applied locally or received through replication. |
| `OnDropped` | `FDropStateChange` | Empty | `BlueprintAssignable` | Dynamic event broadcast when drop is applied locally or received through replication. |
| `ItemWidgetClass` | `TSubclassOf<ULimenItemWidget>` | Null | `EditAnywhere, Category="Item"` | Widget class instantiated by `GetItemWidget`. |
| `ItemTags` | `FGameplayTagContainer` | Empty | `EditDefaultsOnly, Category="Item"` | Gameplay tags used by `HasGameplayTag` and `GetTags`. |
| `ItemActionsClass` | `TArray<TSubclassOf<ULimenItemAction>>` | Empty | `EditDefaultsOnly, Category="Item|Item Actions"` | Action classes instantiated on authority during post-component initialization. |
| `ItemQuantity` | `int32` | `1` | `EditAnywhere, BlueprintReadOnly, ClampMin="1"` | Units represented by this actor. Setter does not clamp its value. |
| `DisplayName` | `FText` | Empty | `EditAnywhere, BlueprintReadOnly` | User-facing item name. |
| `Description` | `FText` | Empty | `EditAnywhere, BlueprintReadOnly` | User-facing description. |
| `ItemImage` | `TObjectPtr<UTexture>` | Null | `EditAnywhere, BlueprintReadOnly` | Item image returned to UI. |
| `PickUpState` | `FLimenItemBase_PickUpState` | Default state (`bIsDropped=false`) | `ReplicatedUsing=OnRep_PickUpState` | Controller/pawn and dropped flag for the item's pickup lifecycle. |
| `ReplicatedItemActions` | `FReplicatedItemActionList` | Empty | `Replicated` | Action object instances created for this item. |
| `ItemWidget` | `TWeakObjectPtr<ULimenItemWidget>` | Unset | Private, mutable | Cached item widget instance. |

The module declares native gameplay tags `Limen::Interaction::ItemTags::Hold` (`Limen.Item.Hold`) and `Discard` (`Limen.Item.Discard`). It also declares the `FItemActionRequest` dynamic delegate type (`TSubclassOf<ALimenItemBase>, AController*, APawn*`); the base class has no property that broadcasts it.

## Functions

### Construction and initialization
```cpp
explicit ALimenItemBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
virtual void PostInitializeComponents() override;
```
* **Behavior:** Constructor sets quantity to one. Replication registers pickup state and action list as push-based properties. On authority, `PostInitializeComponents` creates one action UObject per configured action class, checks invalid entries and skips them, binds each action to this item with `SetupAction`, then marks the fast array dirty.

### Inventory-item accessors
```cpp
virtual UTexture* GetItemImage() const override;
virtual const FText& GetDisplayName() const override;
virtual const FText& GetDescription() const override;
virtual int32 GetItemQuantity() const override;
virtual TArray<ULimenItemAction*> GetItemActions() const override;
virtual AActor* GetActor() override;
virtual bool HasGameplayTag(const FGameplayTag& Test) const override;
virtual bool HasGameplayTag(const FNativeGameplayTag& Test) const override;
virtual const FGameplayTagContainer& GetTags() const override;
virtual UStaticMeshComponent* GetStaticMesh() const override;
virtual USkeletalMeshComponent* GetSkeletalMesh() const override;
virtual UMeshComponent* GetMesh() const override;
```
* **Returns:** Metadata accessors return the configured fields, `GetActor` returns `this`, tag checks use `ItemTags.HasTag` (native tags delegate through `GetTag()`), and `GetItemActions` returns action pointers from the replicated list. Base static/skeletal mesh accessors return null; `GetMesh` returns the static mesh if non-null, otherwise the skeletal mesh.

### Pickup and drop
```cpp
virtual void PickUp(AController* InController, APawn* InPawn) override;
virtual void Drop(AController* InController, APawn* InPawn) override;
virtual bool IsDropped() const override;
FLimenItemBase_PickUpState GetPickUpState() const;
```
* **Behavior:** `PickUp` and `Drop` assert authority, write controller/pawn and dropped flag, mark replicated state dirty, invoke the corresponding virtual post-hook and broadcast the corresponding dynamic event. `IsDropped` returns the flag; `GetPickUpState` returns a copy. Replication receive applies the same hook and event according to the replicated flag.

### Item quantity and widget accessors
```cpp
void SetItemQuantity(const int32 InItemQuantity);
void SetItemWidgetClass(const TSubclassOf<ULimenItemWidget>& InClass);
ULimenItemWidget* GetItemWidget() const;
```
* **Behavior:** Quantity and widget class setters store the supplied values without validation. `GetItemWidget` returns an existing live cached widget; otherwise, if a class is configured, creates one in this actor's world, binds this item when creation succeeds, caches it weakly and returns it. Returns null when no class/world or creation fails.

### Interaction and overridable item hooks
```cpp
virtual void Interact(AController* InController, APawn* InPawn) override;
virtual void InteractionStopped(AController* InController, APawn* InPawn) override;
virtual void PickedUp(AController* InController, APawn* InPawn);
virtual void Dropped(AController* InController, APawn* InPawn);
```
* **Behavior:** `Interact` and `InteractionStopped` only call their `ALimenInteractable` base implementations. The base `PickedUp` deactivates all attached interactable components; `Dropped` activates them with reset enabled. Override hooks to customize this and call the base if collision/interaction toggling is desired.

### `OnRep_PickUpState`
```cpp
void OnRep_PickUpState();
```
* **Specifiers:** `UFUNCTION()`.
* **Behavior:** When dropped, invokes `Dropped` and broadcasts `OnDropped`; otherwise invokes `PickedUp` and broadcasts `OnPickedUp`.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnPickedUp` | `FDropStateChange()` | After authoritative `PickUp` and when replicated state reports not dropped. |
| `OnDropped` | `FDropStateChange()` | After authoritative `Drop` and when replicated state reports dropped. |

## Lifecycle & Usage Notes

Configured action objects are created only on authority in `PostInitializeComponents`; action instances then replicate through the item's fast array. Pickup/drop mutators require authority. Item quantity has an editor clamp but the C++ setter itself does not clamp. An actor using a nonzero item quantity in `ULimenInventoryComponent` may be split into one-quantity actor instances when added.

## Related
* [Items and Item Actions System](limen-interaction-system-items.md)
* [Items Quick Start](limen-interaction-quickstart-items.md)
* [Interactable Actor API](limen-interaction-api-alimen-interactable.md)
* [Inventory Item Interface API](limen-interaction-api-ilimen-inventory-item.md)
* [Item Action API](limen-interaction-api-ulimen-item-action.md)
* [Pickup State API](limen-interaction-api-flimen-item-base-pick-up-state.md)
* [Replicated Item Action List API](limen-interaction-api-freplicated-item-action-list.md)