// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Casts.h"
#include "UObject/LimenReplicatedUObject.h"
#include "LimenItemAction.generated.h"


class AController;
class ALimenItemBase;

/**
 * 
 */
UCLASS(Abstract, BlueprintType, Blueprintable)
class LIMENINTERACTION_API ULimenItemAction : public ULimenReplicatedUObject
{
	GENERATED_BODY()

public:
	ULimenItemAction();
	
	virtual void SetupAction(ALimenItemBase* InItem);
	UFUNCTION(BlueprintCallable, Category="Limen|Items")
	virtual void ActivateAction(AController* InController, APawn* InPawn);
	UFUNCTION(BlueprintCallable, Category="Limen|Items")
	virtual void DeactivateAction(AController* InController, APawn* InPawn);
	
	UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
	virtual bool CanPerformAction() const;
	UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
	const FText& GetDisplayName() const;
	UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
	const FText& GetDescription() const;
	UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
	ALimenItemBase* GetBoundItem() const;
	template<typename T>
	T* GetBoundItem()
	{
		return Cast<T>(GetBoundItem());
	}
	template<typename T>
	T* GetBoundItemChecked()
	{
		return CastChecked<T>(GetBoundItem());
	}

protected:
	UPROPERTY(EditDefaultsOnly, Category="Item Action")
	FText ActionDisplayName;
	UPROPERTY(EditDefaultsOnly, Category="Item Action")
	FText ActionDescription;

private:
	TWeakObjectPtr<ALimenItemBase> BoundItem;
};
