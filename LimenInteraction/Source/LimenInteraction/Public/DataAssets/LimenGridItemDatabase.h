// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LimenGridItemDatabase.generated.h"


class ILimenInventoryItem;
class ALimenItemBase;

USTRUCT()
struct LIMENINTERACTION_API FGridItemDefinition
{
	GENERATED_BODY()
	
	FGridItemDefinition()
	{
		Class = nullptr;
		Size = FIntVector2(1);
		Icon.TintColor = FSlateColor(FLinearColor::Transparent);
		bCanStack = false;
		StackLimit = 2;
	}

	explicit FGridItemDefinition(const TScriptInterface<ILimenInventoryItem>& Item);
	
	UPROPERTY(EditAnywhere, meta=(MustImplement="/Script/LimenInteraction.LimenInventoryItem"))
	TSubclassOf<AActor> Class = nullptr;
	
	UPROPERTY(EditAnywhere)
	FIntVector2 Size = FIntVector2(1);
	
	UPROPERTY(EditAnywhere)
	FSlateBrush Icon;

	UPROPERTY(EditAnywhere)
	bool bCanStack = false;

	UPROPERTY(EditAnywhere, meta = (EditCondition = "bCanStack", ClampMin = 2))
	int32 StackLimit = 2;
	
	bool operator==(const FGridItemDefinition& Other) const;
	bool operator==(const TScriptInterface<ILimenInventoryItem>& Item) const;
	bool operator==(const TSubclassOf<AActor>& InClass) const;
};

FORCEINLINE uint32 GetTypeHash(const FGridItemDefinition& In)
{
	return GetTypeHash(In.Class);
}


/**
 * 
 */
UCLASS()
class LIMENINTERACTION_API ULimenGridItemDatabase : public UDataAsset
{
	GENERATED_BODY()
	
public:
	const FGridItemDefinition* GetItemDefinition(const TScriptInterface<ILimenInventoryItem>& InItem) const;
	const FGridItemDefinition& GetItemDefinitionChecked(const TScriptInterface<ILimenInventoryItem>& InItem) const;

protected:
	UPROPERTY(EditAnywhere)
	TSet<FGridItemDefinition> ItemDefinitions;
};
