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
	
	/** Initializes a one-cell, non-stackable default definition. */
	FGridItemDefinition()
	{
		Class = nullptr;
		Size = FIntVector2(1);
		Icon.TintColor = FSlateColor(FLinearColor::Transparent);
		bCanStack = false;
		StackLimit = 2;
	}

	/** Builds a definition using data exposed by the supplied inventory item. */
	explicit FGridItemDefinition(const TScriptInterface<ILimenInventoryItem>& Item);
	
	/** Actor class that uses this grid definition. */
	UPROPERTY(EditAnywhere, meta=(MustImplement="/Script/LimenInteraction.LimenInventoryItem"))
	TSubclassOf<AActor> Class = nullptr;
	
	/** Width and height of this item in grid cells. */
	UPROPERTY(EditAnywhere)
	FIntVector2 Size = FIntVector2(1);

	/** Icon shown for the item in grid inventory widgets. */
	UPROPERTY(EditAnywhere)
	FSlateBrush Icon;

	/** Whether instances of this item may share a stack. */
	UPROPERTY(EditAnywhere)
	bool bCanStack = false;

	/** Maximum number of instances allowed in one stack. */
	UPROPERTY(EditAnywhere, meta = (EditCondition = "bCanStack", ClampMin = 2))
	int32 StackLimit = 2;
	
	/** Compares definitions by their configured item class and data. */
	bool operator==(const FGridItemDefinition& Other) const;
	/** Tests whether the definition applies to the supplied item instance. */
	bool operator==(const TScriptInterface<ILimenInventoryItem>& Item) const;
	/** Tests whether the definition applies to the supplied actor class. */
	bool operator==(const TSubclassOf<AActor>& InClass) const;
};

/** Returns the hash for a grid item definition based on its item class. */
FORCEINLINE uint32 GetTypeHash(const FGridItemDefinition& In)
{
	return GetTypeHash(In.Class);
}


/** Data asset mapping inventory item classes to grid dimensions and stacking rules. */
UCLASS()
class LIMENINTERACTION_API ULimenGridItemDatabase : public UDataAsset
{
	GENERATED_BODY()
	
public:
	/** Finds the definition matching an item, or null when no definition exists. */
	const FGridItemDefinition* GetItemDefinition(const TScriptInterface<ILimenInventoryItem>& InItem) const;
	/** Finds the definition matching an item and asserts if none is configured. */
	const FGridItemDefinition& GetItemDefinitionChecked(const TScriptInterface<ILimenInventoryItem>& InItem) const;

protected:
	/** Item definitions available to inventories using this data asset. */
	UPROPERTY(EditAnywhere)
	TSet<FGridItemDefinition> ItemDefinitions;
};
