// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Casts.h"
#include "UObject/LimenReplicatedUObject.h"
#include "LimenItemAction.generated.h"


class AController;
class ALimenItemBase;

/** Replicated action object bound to an inventory item. */
UCLASS(Abstract, BlueprintType, Blueprintable)
class LIMENINTERACTION_API ULimenItemAction : public ULimenReplicatedUObject
{
	GENERATED_BODY()

public:
	/** Creates an unbound item action. */
	ULimenItemAction();
	
	/** Binds the action to its owning item during item setup. */
	virtual void SetupAction(ALimenItemBase* InItem);
	/** Performs this action for the supplied interaction context. */
	UFUNCTION(BlueprintCallable, Category="Limen|Items")
	virtual void ActivateAction(AController* InController, APawn* InPawn);
	/** Ends this action for the supplied interaction context. */
	UFUNCTION(BlueprintCallable, Category="Limen|Items")
	virtual void DeactivateAction(AController* InController, APawn* InPawn);
	
	/** Returns whether this action is currently available to perform. */
	UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
	virtual bool CanPerformAction() const;
	/** Returns the user-facing action name. */
	UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
	const FText& GetDisplayName() const;
	/** Returns the user-facing action description. */
	UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
	const FText& GetDescription() const;
	/** Returns the item to which this action is bound. */
	UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
	ALimenItemBase* GetBoundItem() const;
	/** Returns the bound item cast to the requested UObject type, or null on mismatch. */
	template<typename T>
	T* GetBoundItem()
	{
		return Cast<T>(GetBoundItem());
	}
	/** Returns the bound item cast to the requested type, asserting if the cast fails. */
	template<typename T>
	T* GetBoundItemChecked()
	{
		return CastChecked<T>(GetBoundItem());
	}

protected:
	/** Name shown for this action in item menus. */
	UPROPERTY(EditDefaultsOnly, Category="Item Action")
	FText ActionDisplayName;
	/** Description shown for this action in item menus. */
	UPROPERTY(EditDefaultsOnly, Category="Item Action")
	FText ActionDescription;

private:
	/** Item that owns this action instance. */
	TWeakObjectPtr<ALimenItemBase> BoundItem;
};
