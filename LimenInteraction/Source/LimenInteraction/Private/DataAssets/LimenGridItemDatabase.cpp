// Copyright FaceSoftware. All rights reserved.


#include "DataAssets/LimenGridItemDatabase.h"

#include "Items/LimenItemBase.h"


FGridItemDefinition::FGridItemDefinition(const TScriptInterface<ILimenInventoryItem>& Item)
{
	if (Item && Item->GetActor())
	{
		Class = Item->GetActor()->GetClass();
	}
}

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
	if (!InItem) { return nullptr; }
	if (!InItem->GetActor()) { return nullptr; }
	return ItemDefinitions.FindByHash(GetTypeHash(InItem->GetActor()->GetClass()), FGridItemDefinition(InItem));
}

const FGridItemDefinition& ULimenGridItemDatabase::GetItemDefinitionChecked(const TScriptInterface<ILimenInventoryItem>& InItem) const
{
	const FGridItemDefinition* Definition = ItemDefinitions.FindByHash(GetTypeHash(InItem->GetActor()->GetClass()), FGridItemDefinition(InItem));
	check(Definition)
	return *Definition;
}
