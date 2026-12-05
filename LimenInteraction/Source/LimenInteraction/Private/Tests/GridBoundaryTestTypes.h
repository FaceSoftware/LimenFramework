// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/LimenGridInventoryComponent.h"
#include "DataAssets/LimenGridItemDatabase.h"
#include "GridBoundaryTestTypes.generated.h"

UCLASS(NotBlueprintable, Transient)
class ULimenGridBoundaryDatabase : public ULimenGridItemDatabase
{
	GENERATED_BODY()

public:
	void AddDefinition(const FGridItemDefinition& Definition) { ItemDefinitions.Add(Definition); }
};

UCLASS(NotBlueprintable, Transient)
class ULimenGridBoundaryInventory : public ULimenGridInventoryComponent
{
	GENERATED_BODY()

public:
	void Configure(const FIntVector2& InSize, ULimenGridItemDatabase* Database)
	{
		Size = InSize;
		ItemDatabase = Database;
	}
};