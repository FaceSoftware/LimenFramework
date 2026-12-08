// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NativeGameplayTags.h"
#include "Interactables/LimenInteractable.h"
#include "Interfaces/LimenInventoryItem.h"
#include "ItemActions/LimenItemAction.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "Network/LimenNetworkUtils.h"
#include "LimenItemBase.generated.h"


class ULimenItemWidget;
class UMeshComponent;
class UTexture;
class ULimenItemAction;
class ALimenItemBase;

namespace Limen::Interaction::ItemTags
{
	/// The following tags are examples:
	/// 
	/// Can hold the item?
	LIMENINTERACTION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hold)
	/// Can discard the item?
	LIMENINTERACTION_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Discard)
}

/** Controller, pawn, and drop state associated with an item's pickup lifecycle. */
USTRUCT()
struct FLimenItemBase_PickUpState
{
	GENERATED_BODY()

	/** Controller associated with the current pickup state. */
	UPROPERTY()
	TObjectPtr<AController> InController;
	/** Pawn associated with the current pickup state. */
	UPROPERTY()
	TObjectPtr<APawn> InPawn;
	/** Whether the item is currently dropped. */
	UPROPERTY()
	bool bIsDropped = false;
};

struct FReplicatedItemActionList;

/** Fast-array entry pairing a replicated action instance with its owning item. */
USTRUCT()
struct FReplicatedItemAction : public FFastArraySerializerItem
{
	GENERATED_BODY()
	
	/** Replicated action object. */
	UPROPERTY()
	TObjectPtr<ULimenItemAction> ItemAction;
	/** Item associated with this action entry. */
	UPROPERTY()
	TObjectPtr<ALimenItemBase> Item;
	/** Creates an empty replicated action entry. */
	FReplicatedItemAction() = default;
	/** Creates an action entry for the given action and item. */
	FReplicatedItemAction(ULimenItemAction* Action, ALimenItemBase* Item) : ItemAction(Action), Item(Item)
	{
	}
	
	/** Fast-array callback invoked before this entry is removed on a client. */
	void PreReplicatedRemove(const FReplicatedItemActionList& InArraySerializer) {}
	/** Fast-array callback invoked after this entry is added on a client. */
	void PostReplicatedAdd(const FReplicatedItemActionList& InArraySerializer) {}
	/** Fast-array callback invoked after this entry changes on a client. */
	void PostReplicatedChange(const FReplicatedItemActionList& InArraySerializer) {}
	/** Returns a diagnostic representation of this entry. */
	FString GetDebugString();
};

/** Fast-array serializer for an item's replicated action entries. */
USTRUCT()
struct FReplicatedItemActionList : public FFastArraySerializer
{
	GENERATED_BODY()
	
	/** Replicated item-action entries. */
	UPROPERTY()
	TArray<FReplicatedItemAction> Items;
	/** Serializes deltas for this fast array over the network. */
	bool NetDeltaSerialize(FNetDeltaSerializeInfo & DeltaParms)
	{
		return FastArrayDeltaSerialize<FReplicatedItemAction, FReplicatedItemActionList>( Items, DeltaParms, *this );
	}
	
	/** Fast-array callback before entries are removed from the local array. */
	inline void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize) { }
	/** Fast-array callback after entries are added to the local array. */
	inline void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize) { }
	/** Fast-array callback after entries are changed in the local array. */
	inline void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize) { }
};
DECLARE_STRUCT_OPS_TYPE_TRAITS(FReplicatedItemActionList);

/** Dynamic delegate for requests to perform an item action in a controller/pawn context. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FItemActionRequest, TSubclassOf<ALimenItemBase>, Item, AController*, InController, APawn*, InPawn);

/** Interactable inventory item actor with replicated quantity, pickup state, and actions. */
UCLASS(Abstract, Blueprintable, BlueprintType)
class LIMENINTERACTION_API ALimenItemBase : public ALimenInteractable, public ILimenInventoryItem
{
	GENERATED_BODY()

public:
	/** Delegate broadcast when the item's picked-up or dropped state changes. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDropStateChange);
	/** Broadcast when the item is picked up. */
	UPROPERTY(BlueprintAssignable)
	FDropStateChange OnPickedUp;
	/** Broadcast when the item is dropped. */
	UPROPERTY(BlueprintAssignable)
	FDropStateChange OnDropped;

	/** Constructs the item actor. */
	explicit ALimenItemBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	/** Registers replicated properties for this item. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** Initializes item components and action instances. */
	virtual void PostInitializeComponents() override;

#pragma region ILimenInventoryItem
	
	/** Returns the item's image texture. */
	virtual UTexture* GetItemImage() const override;
	/** Returns the item's display name. */
	virtual const FText& GetDisplayName() const override;
	/** Returns the item's descriptive text. */
	virtual const FText& GetDescription() const override;
	/** Returns the quantity represented by this actor. */
	virtual int32 GetItemQuantity() const override;
	/** Returns the actions associated with this item. */
	virtual TArray<ULimenItemAction*> GetItemActions() const override;
	/** Returns this item actor. */
	virtual AActor* GetActor() override;
	/** Tests whether this item has the specified gameplay tag. */
	virtual bool HasGameplayTag(const FGameplayTag& Test) const override;
	/** Tests whether this item has the specified native gameplay tag. */
	virtual bool HasGameplayTag(const FNativeGameplayTag& Test) const override;
	/** Returns all gameplay tags assigned to this item. */
	virtual const FGameplayTagContainer& GetTags() const override;
	/** Returns the item's static mesh component, if any. */
	virtual UStaticMeshComponent* GetStaticMesh() const override;
	/** Returns the item's skeletal mesh component, if any. */
	virtual USkeletalMeshComponent* GetSkeletalMesh() const override;
	/** Returns the item's mesh component, if any. */
	virtual UMeshComponent* GetMesh() const override;
	/** Picks up this item for the supplied controller and pawn. */
	virtual void PickUp(AController* InController, APawn* InPawn) override;
	/** Drops this item for the supplied controller and pawn. */
	virtual void Drop(AController* InController, APawn* InPawn) override;
	/** Returns whether this item is currently dropped. */
	virtual bool IsDropped() const override;
	
#pragma endregion
	
	/** Sets the quantity represented by this item actor. */
	void SetItemQuantity(const int32 InItemQuantity);
	/** Sets the widget class used to represent this item in inventory UI. */
	void SetItemWidgetClass(const TSubclassOf<ULimenItemWidget>& InClass);
	/** Returns the item widget, creating it when needed. */
	ULimenItemWidget* GetItemWidget() const;
	/** Returns the current replicated pickup state. */
	FLimenItemBase_PickUpState GetPickUpState() const;

protected:
	/** Widget class used to represent this item in inventory UI. */
	UPROPERTY(EditAnywhere, Category="Item")
	TSubclassOf<ULimenItemWidget> ItemWidgetClass;
	/** Gameplay tags describing this item. */
	UPROPERTY(EditDefaultsOnly, Category="Item")
	FGameplayTagContainer ItemTags;
	/** Action classes instantiated and associated with this item. */
	UPROPERTY(EditDefaultsOnly, Category="Item|Item Actions")
	TArray<TSubclassOf<ULimenItemAction>> ItemActionsClass;

	/** Number of item units represented by this actor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item|Item Parameters", meta=(ClampMin="1"))
	int32 ItemQuantity;
	/** User-facing item name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item|Item Parameters")
	FText DisplayName;
	/** User-facing item description. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item|Item Parameters")
	FText Description;
	/** Image used to represent this item. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item|Item Parameters")
	TObjectPtr<UTexture> ItemImage;

	/** Begins pickup behavior when this item is interacted with. */
	virtual void Interact(AController* InController, APawn* InPawn) override;
	/** Ends pickup behavior when interaction stops. */
	virtual void InteractionStopped(AController* InController, APawn* InPawn) override;
	/** Called after the item has been picked up. */
	virtual void PickedUp(AController* InController, APawn* InPawn);
	/** Called after the item has been dropped. */
	virtual void Dropped(AController* InController, APawn* InPawn);
	
private:
	/** Replicated controller, pawn, and dropped state for this item. */
	UPROPERTY(ReplicatedUsing=OnRep_PickUpState)
	FLimenItemBase_PickUpState PickUpState;
	/** Replicated list of actions associated with this item. */
	UPROPERTY(Replicated)
	FReplicatedItemActionList ReplicatedItemActions;
	/** Cached item widget instance, if one has been created. */
	mutable TWeakObjectPtr<ULimenItemWidget> ItemWidget;

	/** Handles changes to the replicated pickup state. */
	UFUNCTION()
	void OnRep_PickUpState();
};
