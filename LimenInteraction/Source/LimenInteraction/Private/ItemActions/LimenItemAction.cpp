// Copyright Face Software. All Rights Reserved.


#include "ItemActions/LimenItemAction.h"

#include "Items/LimenItemBase.h"


ULimenItemAction::ULimenItemAction()
{
	ActionDisplayName = FText::FromString(TEXT("DefaultActionDisplayName"));
	ActionDescription = FText::FromString(TEXT("DefaultActionDescription"));
}

void ULimenItemAction::SetupAction(ALimenItemBase* InItem)
{
	check(InItem != nullptr);
	BoundItem = InItem;
}

void ULimenItemAction::ActivateAction(AController* InController, APawn* InPawn)
{
}

void ULimenItemAction::DeactivateAction(AController* InController, APawn* InPawn)
{
}

bool ULimenItemAction::CanPerformAction() const
{
	return true;
}

const FText& ULimenItemAction::GetDisplayName() const
{
	return ActionDisplayName;
}

const FText& ULimenItemAction::GetDescription() const
{
	return ActionDescription;
}

ALimenItemBase* ULimenItemAction::GetBoundItem() const
{
	if (ALimenItemBase* Item = BoundItem.Get()) { return Item; }
	// BoundItem is only set on the authority; actions are created with their item as outer.
	return GetTypedOuter<ALimenItemBase>();
}
