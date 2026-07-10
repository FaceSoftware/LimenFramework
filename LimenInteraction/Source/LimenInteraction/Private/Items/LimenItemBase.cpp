// Copyright Face Software. All Rights Reserved.


#include "Items/LimenItemBase.h"

#include "TextureResource.h"
#include "TimerManager.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/Interactable/LimenInteractableComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/Pawn.h"
#include "ItemActions/LimenItemAction.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Widgets/LimenItemWidget.h"


namespace Limen::Interaction::ItemTags
{
	UE_DEFINE_GAMEPLAY_TAG(Hold, TEXT("Limen.Item.Hold"))
	UE_DEFINE_GAMEPLAY_TAG(Discard, TEXT("Limen.Item.Discard"))
}


FString FReplicatedItemAction::GetDebugString()

{
	static const FString ItemNameTag = TEXT("%ITEM%");
	static const FString ActionNameTag = TEXT("%ACTION%");
	static const FString InvalidText = TEXT("INVALID");
		
	const FString ItemName = [&]
	{
		if (!Item) { return InvalidText; }
		
		FString Name = Item->GetDisplayName().ToString();
		Name.ReplaceInline(TEXT(" "), TEXT("_"));
		return Name;
	}();
	const FString ActionName = [&]
	{
		if (!ItemAction) { return InvalidText; }
		
		FString Name = ItemAction->GetDisplayName().ToString();
		Name.ReplaceInline(TEXT(" "), TEXT("_"));
		return Name;
	}();
	
	
	FString DebugData = ItemNameTag + TEXT("_Action_") + ActionNameTag;
	
		
	DebugData.ReplaceInline(*ActionNameTag, *ActionName);
	DebugData.ReplaceInline(*ItemNameTag, *ItemName);
	
	return DebugData;
}

ALimenItemBase::ALimenItemBase(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	ItemQuantity = 1;
}

void ALimenItemBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, PickUpState, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ReplicatedItemActions, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, PrimaryItemAction, Params);
}

void ALimenItemBase::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	
	if (HasAuthority())
	{
		for (const TSubclassOf<ULimenItemAction>& ActionClass : ItemActionsClass)
		{
			if (!ensureAlwaysMsgf(ActionClass != nullptr, TEXT("This item contains an invalid item action. Please remove it to prevent unnecessary overhead!!")))
			{
				continue;
			}
			
			ULimenItemAction* Action = NewObject<ULimenItemAction>(this, ActionClass);
			Action->SetupAction(this);
			
			const int32 Index = ReplicatedItemActions.Items.Add(FReplicatedItemAction(Action, this));
			ReplicatedItemActions.MarkItemDirty(ReplicatedItemActions.Items[Index]);
		}
		
		if (PrimaryItemActionClass)
		{
			PrimaryItemAction = NewObject<ULimenItemAction>(this, PrimaryItemActionClass);
			PrimaryItemAction->SetupAction(this);
		}
		
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PrimaryItemAction, this)
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ReplicatedItemActions, this)
	}
}

void ALimenItemBase::OnRep_PickUpState()
{
	if (PickUpState.bIsDropped)
	{
		Dropped(PickUpState.InController.Get(), PickUpState.InPawn.Get());
		OnDropped.Broadcast();
	}
	else
	{
		PickedUp(PickUpState.InController.Get(), PickUpState.InPawn.Get());
		OnPickedUp.Broadcast();
	}
}

UTexture* ALimenItemBase::GetItemImage() const
{
	return ItemImage.Get();
}

const FText& ALimenItemBase::GetDisplayName() const
{
	return DisplayName;
}

const FText& ALimenItemBase::GetDescription() const
{
	return Description;
}

TArray<ULimenItemAction*> ALimenItemBase::GetItemActions() const
{
	TArray<ULimenItemAction*> Out;
	Out.Reserve(ReplicatedItemActions.Items.Num());
	
	for (auto& Action : ReplicatedItemActions.Items)
	{
		Out.Push(Action.ItemAction.Get());
	}
	
	return Out;
}

ULimenItemAction* ALimenItemBase::GetPrimaryItemAction() const
{
	return PrimaryItemAction.Get();
}

AActor* ALimenItemBase::GetActor()
{
	return this;
}

bool ALimenItemBase::HasGameplayTag(const FGameplayTag& Test) const
{
	return ItemTags.HasTag(Test);
}

bool ALimenItemBase::HasGameplayTag(const FNativeGameplayTag& Test) const
{
	return HasGameplayTag(Test.GetTag());
}

const FGameplayTagContainer& ALimenItemBase::GetTags() const
{
	return ItemTags;
}

UStaticMeshComponent* ALimenItemBase::GetStaticMesh() const
{
	return nullptr;
}

USkeletalMeshComponent* ALimenItemBase::GetSkeletalMesh() const
{
	return nullptr;
}

UMeshComponent* ALimenItemBase::GetMesh() const
{
	if (UMeshComponent* StaticMesh = GetStaticMesh()) { return StaticMesh; }
	return GetSkeletalMesh();
}

void ALimenItemBase::PickUp(AController* InController, APawn* InPawn)
{
	check(HasAuthority())

	PickUpState.InController = InController;
	PickUpState.InPawn = InPawn;
	PickUpState.bIsDropped = false;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PickUpState, this)

	PickedUp(InController, InPawn);
	OnPickedUp.Broadcast();
}

void ALimenItemBase::Drop(AController* InController, APawn* InPawn)
{
	check(HasAuthority())

	PickUpState.InController = InController;
	PickUpState.InPawn = InPawn;
	PickUpState.bIsDropped = true;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, PickUpState, this)

	Dropped(InController, InPawn);
	OnDropped.Broadcast();
}

bool ALimenItemBase::IsDropped() const
{
	return PickUpState.bIsDropped;
}

int32 ALimenItemBase::GetItemQuantity() const
{
	return ItemQuantity;
}

void ALimenItemBase::SetItemQuantity(const int32 InItemQuantity)
{
	ItemQuantity = InItemQuantity;
}

void ALimenItemBase::SetItemWidgetClass(const TSubclassOf<ULimenItemWidget>& InClass)
{
	ItemWidgetClass = InClass;
}

ULimenItemWidget* ALimenItemBase::GetItemWidget() const
{	
	if (ItemWidgetClass && !ItemWidget.IsValid())
	{
		ItemWidget = CreateWidget<ULimenItemWidget>(GetWorld(), ItemWidgetClass, FName(GetName() + TEXT("_Widget")));
		if (ItemWidget.IsValid())
		{
			ItemWidget->BindItem(this);
		}
	}
	return ItemWidget.Get();
}

void ALimenItemBase::Interact(AController* InController, APawn* InPawn)
{
	Super::Interact(InController, InPawn);
}

void ALimenItemBase::InteractionStopped(AController* InController, APawn* InPawn)
{
	Super::InteractionStopped(InController, InPawn);
}

void ALimenItemBase::PickedUp(AController* InController, APawn* InPawn)
{
	if (HasAuthority()) { SetOwner(InPawn); }

	for (ULimenInteractableComponent*& InteractableComponent : GetInteractableComponents<ULimenInteractableComponent>())
	{
		InteractableComponent->Deactivate();
	}

	if (FMath::IsNearlyZero(PickupAnimationTime))
	{
		RemoveFromGameplay();
	}
	else
	{
		PickUpAnimation(PickupAnimationTime);
		GetWorld()->GetTimerManager().SetTimer(InteractAnimationTimerHandle,
											   this, &ThisClass::RemoveFromGameplay,
											   PickupAnimationTime, false);
	}
}

void ALimenItemBase::Dropped(AController* InController, APawn* InPawn)
{
	if (HasAuthority()) { SetOwner(nullptr); }

	for (ULimenInteractableComponent*& InteractableComponent : GetInteractableComponents<ULimenInteractableComponent>())
	{
		InteractableComponent->Activate(true);
	}

	AddToGameplay();
}

void ALimenItemBase::PickUpAnimation(const float AnimationTime)
{
}
