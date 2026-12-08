// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenGameMenuWidget.h"
#include "LimenInventoryWidget.generated.h"


class ULimenInventoryComponent;
class ALimenItemBase;


/** Delegate broadcast when an item requests an action-selection UI. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FItemActionUIRequest, ULimenItemAction*, ActionRequest);

/** Base inventory menu widget that binds to an inventory component. */
UCLASS(Abstract, Blueprintable)
class LIMENINTERACTION_API ULimenInventoryWidget : public ULimenGameMenuWidget
{
	GENERATED_BODY()
	
public:
	/** Broadcast when an item action UI is requested. */
	UPROPERTY(BlueprintAssignable, BlueprintCallable)
	FItemActionUIRequest OnItemActionRequested;

	/** Initializes the inventory widget. */
	virtual void NativeConstruct() override;
	
	/** Binds this widget to an inventory component. */
	UFUNCTION(BlueprintCallable)
	void BindInventory(ULimenInventoryComponent* NewBoundInventory);

protected:	
	/** Returns the inventory component bound to this widget. */
	UFUNCTION(BlueprintCallable, Category="Limen|Inventory Widget")
	ULimenInventoryComponent* GetBoundInventory() const;

	/** Blueprint event called after an inventory has been bound. */
	UFUNCTION(BlueprintImplementableEvent)
	void InventoryBound(ULimenInventoryComponent* Inventory);

private:
	/** Inventory component currently bound to this widget. */
	UPROPERTY()
	TObjectPtr<ULimenInventoryComponent> BoundInventory;
};
