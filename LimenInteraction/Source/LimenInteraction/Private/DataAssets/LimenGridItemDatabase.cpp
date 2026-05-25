// Copyright FaceSoftware. All rights reserved.


#include "DataAssets/LimenGridItemDatabase.h"

#include "Items/LimenItemBase.h"


bool FGridItemDefinition::operator==(const FGridItemDefinition& Other) const
{
	return Class == Other.Class;
}

bool FGridItemDefinition::operator==(const TScriptInterface<ILimenInventoryItem>& Item) const
{
	if (Item == nullptr)
	{
		return Class == nullptr;
	}
		
	return Class == Item->GetActor()->GetClass();
}

bool FGridItemDefinition::operator==(const TSubclassOf<AActor>& InClass) const
{
	return Class == InClass;
}

const FGridItemDefinition* ULimenGridItemDatabase::GetItemDefinition(const TScriptInterface<ILimenInventoryItem>& InItem) const
{
	return ItemDefinitions.FindByKey(InItem);
}

const FGridItemDefinition& ULimenGridItemDatabase::GetItemDefinitionChecked(const TScriptInterface<ILimenInventoryItem>& InItem) const
{
	auto* Element = ItemDefinitions.FindByKey(InItem);
	check(Element)
	return *Element;
}
