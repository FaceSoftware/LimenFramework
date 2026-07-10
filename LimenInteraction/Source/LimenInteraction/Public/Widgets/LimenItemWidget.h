// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenWidget.h"
#include "LimenItemWidget.generated.h"

class ALimenItemBase;


/**
 * 
 */
UCLASS()
class LIMENINTERACTION_API ULimenItemWidget : public ULimenWidget
{
	GENERATED_BODY()
	
public:
	explicit ULimenItemWidget(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
	void BindItem(const ALimenItemBase* InItem);
	const ALimenItemBase* GetBoundItem() const;
	
protected:
	virtual void NativeConstruct() override;
	/**
	 * @brief Event fired when the bound item is updated. Guaranteed to run after the widget is constructed.
	 * @param InItem The item that was bound to this widget.
	 */
	virtual void ItemBound(const ALimenItemBase* InItem) PURE_VIRTUAL(ULimenItemWidget::ItemBound)
	
private:
	bool bHasRunBoundLogic;
	TWeakObjectPtr<const ALimenItemBase> BoundItem;
};
