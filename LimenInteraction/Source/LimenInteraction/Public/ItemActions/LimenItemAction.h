// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/LimenReplicatedUObject.h"
#include "LimenItemAction.generated.h"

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
	
	UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
	virtual bool CanPerformAction() const;
	UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
	const FText& GetDisplayName() const;
	UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
	const FText& GetDescription() const;
	UFUNCTION(BlueprintCallable, Category="Limen|Item Actions")
	ALimenItemBase* GetBoundItem() const;

protected:
	UPROPERTY(EditDefaultsOnly, Category="Item Action")
	FText ActionDisplayName;
	UPROPERTY(EditDefaultsOnly, Category="Item Action")
	FText ActionDescription;

private:
	UPROPERTY()
	TObjectPtr<ALimenItemBase> BoundItem;
};
