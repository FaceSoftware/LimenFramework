// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenWidget.h"
#include "LimenItemWidget.generated.h"

class ALimenItemBase;


/** Base widget that displays a bound inventory item. */
UCLASS()
class LIMENINTERACTION_API ULimenItemWidget : public ULimenWidget
{
	GENERATED_BODY()
	
public:
	/** Creates the item widget. */
	explicit ULimenItemWidget(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
	/** Binds this widget to the item whose data it displays. */
	void BindItem(const ALimenItemBase* InItem);
	/** Returns the item bound to this widget. */
	const ALimenItemBase* GetBoundItem() const;
	
protected:
	/** Initializes the widget after construction. */
	virtual void NativeConstruct() override;
	/**
	 * @brief Event fired when the bound item is updated. Guaranteed to run after the widget is constructed.
	 * @param InItem The item that was bound to this widget.
	 */
	virtual void ItemBound(const ALimenItemBase* InItem) PURE_VIRTUAL(ULimenItemWidget::ItemBound)
	
private:
	/** Whether the item-bound callback has run after construction. */
	bool bHasRunBoundLogic;
	/** Item currently bound to this widget. */
	TWeakObjectPtr<const ALimenItemBase> BoundItem;
};
