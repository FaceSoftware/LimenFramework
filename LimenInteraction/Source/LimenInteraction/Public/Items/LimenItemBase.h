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

USTRUCT()
struct FLimenItemBase_PickUpState
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<AController> InController;
	UPROPERTY()
	TObjectPtr<APawn> InPawn;
	UPROPERTY()
	bool bIsDropped = false;
};

struct FReplicatedItemActionList;

USTRUCT()
struct FReplicatedItemAction : public FFastArraySerializerItem
{
	GENERATED_BODY()
	
	UPROPERTY()
	TObjectPtr<ULimenItemAction> ItemAction;
	UPROPERTY()
	TObjectPtr<ALimenItemBase> Item;
	
	FReplicatedItemAction() = default;
	FReplicatedItemAction(ULimenItemAction* Action, ALimenItemBase* Item) : ItemAction(Action), Item(Item)
	{
	}
	
	void PreReplicatedRemove(const FReplicatedItemActionList& InArraySerializer) {}
	void PostReplicatedAdd(const FReplicatedItemActionList& InArraySerializer) {}
	void PostReplicatedChange(const FReplicatedItemActionList& InArraySerializer) {}
	FString GetDebugString();
};

USTRUCT()
struct FReplicatedItemActionList : public FFastArraySerializer
{
	GENERATED_BODY()
	
	UPROPERTY()
	TArray<FReplicatedItemAction> Items;
	
	bool NetDeltaSerialize(FNetDeltaSerializeInfo & DeltaParms)
	{
		return FastArrayDeltaSerialize<FReplicatedItemAction, FReplicatedItemActionList>( Items, DeltaParms, *this );
	}
	
	inline void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize) { }
	inline void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize) { }
	inline void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize) { }
};
DECLARE_STRUCT_OPS_TYPE_TRAITS(FReplicatedItemActionList);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FItemActionRequest, TSubclassOf<ALimenItemBase>, Item, AController*, InController, APawn*, InPawn);

UCLASS(Abstract, Blueprintable, BlueprintType)
class LIMENINTERACTION_API ALimenItemBase : public ALimenInteractable, public ILimenInventoryItem
{
	GENERATED_BODY()

public:
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDropStateChange);
	UPROPERTY(BlueprintAssignable)
	FDropStateChange OnPickedUp;
	UPROPERTY(BlueprintAssignable)
	FDropStateChange OnDropped;

	explicit ALimenItemBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PostInitializeComponents() override;

#pragma region ILimenInventoryItem
	
	virtual UTexture* GetItemImage() const override;
	virtual const FText& GetDisplayName() const override;
	virtual const FText& GetDescription() const override;
	virtual int32 GetItemQuantity() const override;
	virtual TArray<ULimenItemAction*> GetItemActions() const override;
	virtual ULimenItemAction* GetPrimaryItemAction() const override;
	virtual AActor* GetActor() override;
	virtual bool HasGameplayTag(const FGameplayTag& Test) const override;
	virtual bool HasGameplayTag(const FNativeGameplayTag& Test) const override;
	virtual const FGameplayTagContainer& GetTags() const override;
	virtual UStaticMeshComponent* GetStaticMesh() const override;
	virtual USkeletalMeshComponent* GetSkeletalMesh() const override;
	virtual UMeshComponent* GetMesh() const override;
	virtual void PickUp(AController* InController, APawn* InPawn) override;
	virtual void Drop(AController* InController, APawn* InPawn) override;
	virtual bool IsDropped() const override;
	
#pragma endregion
	
	void SetItemQuantity(const int32 InItemQuantity);
	void SetItemWidgetClass(const TSubclassOf<ULimenItemWidget>& InClass);
	
	ULimenItemWidget* GetItemWidget() const;

protected:
	UPROPERTY(EditAnywhere, Category="Item")
	TSubclassOf<ULimenItemWidget> ItemWidgetClass;
	UPROPERTY(EditDefaultsOnly, Category="Item")
	FGameplayTagContainer ItemTags;
	UPROPERTY(EditDefaultsOnly, Category="Item")
	float PickupAnimationTime;
	
	UPROPERTY(EditDefaultsOnly, Category="Item|Item Actions")
	TArray<TSubclassOf<ULimenItemAction>> ItemActionsClass;
	UPROPERTY(EditDefaultsOnly, Category="Item|Item Actions")
	TSubclassOf<ULimenItemAction> PrimaryItemActionClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item|Item Parameters", meta=(ClampMin="1"))
	int32 ItemQuantity;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item|Item Parameters")
	FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item|Item Parameters")
	FText Description;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item|Item Parameters")
	TObjectPtr<UTexture> ItemImage;

	virtual void Interact(AController* InController, APawn* InPawn) override;
	virtual void InteractionStopped(AController* InController, APawn* InPawn) override;
	
	virtual void PickedUp(AController* InController, APawn* InPawn);
	virtual void Dropped(AController* InController, APawn* InPawn);
	virtual void PickUpAnimation(const float AnimationTime);
	
private:
	UPROPERTY(ReplicatedUsing=OnRep_PickUpState)
	FLimenItemBase_PickUpState PickUpState;
	
	UPROPERTY(Replicated)
	FReplicatedItemActionList ReplicatedItemActions;
	UPROPERTY(Replicated)
	TObjectPtr<ULimenItemAction> PrimaryItemAction;
	
	FTimerHandle InteractAnimationTimerHandle;
	
	mutable TWeakObjectPtr<ULimenItemWidget> ItemWidget;

	UFUNCTION()
	void OnRep_PickUpState();
};
