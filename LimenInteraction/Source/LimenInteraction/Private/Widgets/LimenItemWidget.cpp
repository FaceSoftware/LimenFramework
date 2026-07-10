// Copyright FaceSoftware. All rights reserved.


#include "Widgets/LimenItemWidget.h"


ULimenItemWidget::ULimenItemWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer), bHasRunBoundLogic(false)
{
	Visibility = DefaultVisibleState = ESlateVisibility::HitTestInvisible;
	DefaultHiddenState = ESlateVisibility::Collapsed;
}

void ULimenItemWidget::BindItem(const ALimenItemBase* InItem)
{
	BoundItem = InItem;
	if (IsConstructed())
	{
		ItemBound(BoundItem.Get());
		bHasRunBoundLogic = true;
	}
}

const ALimenItemBase* ULimenItemWidget::GetBoundItem() const
{
	return BoundItem.Get();
}

void ULimenItemWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	if (!bHasRunBoundLogic)
	{
		ItemBound(GetBoundItem());
		bHasRunBoundLogic = true;
	}
}
