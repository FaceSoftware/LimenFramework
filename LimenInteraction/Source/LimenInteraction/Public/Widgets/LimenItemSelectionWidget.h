// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenGameMenuWidget.h"
#include "LimenItemSelectionWidget.generated.h"


class ALimenItemBase;

/** Delegate broadcast when an item option is selected. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FItemSelectedDelegate, ALimenItemBase*, item);

/** Widget that presents item options and reports the selected item. */
UCLASS()
class LIMENINTERACTION_API ULimenItemSelectionWidget : public ULimenGameMenuWidget
{
	GENERATED_BODY()

public:
	/** Broadcast when an item is selected. */
	UPROPERTY(BlueprintAssignable)
	FItemSelectedDelegate OnItemSelected;
	
	/** Sets the item classes available for selection. */
	UFUNCTION(BlueprintCallable)
	void SetAvailableItemOptions(const TArray<TSubclassOf<ALimenItemBase>>& InOptions);
	/** Notifies the widget that an item has been selected. */
	UFUNCTION(BlueprintCallable)
	void NotifyItemSelected(ALimenItemBase* Item);

protected:
	/** Blueprint event called when the available item options change. */
	UFUNCTION(BlueprintImplementableEvent)
	void AvailableItemsUpdated(const TArray<TSubclassOf<ALimenItemBase>>& ItemClasses);

private:
	/** Item classes currently available for selection. */
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess="true"))
	TArray<TSubclassOf<ALimenItemBase>> Options;
};
