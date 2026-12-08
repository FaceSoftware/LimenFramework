// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/LimenGridInventoryComponent.h"
#include "DataAssets/LimenGridItemDatabase.h"
#include "GridBoundaryTestTypes.generated.h"

/** Test database that accepts grid item definitions directly. */
UCLASS(NotBlueprintable, Transient)
class ULimenGridBoundaryDatabase : public ULimenGridItemDatabase
{
	GENERATED_BODY()

public:
	/** Adds a definition to the database's test-only definition list. */
	void AddDefinition(const FGridItemDefinition& Definition) { ItemDefinitions.Add(Definition); }
};

/** Test inventory exposing grid size and item database configuration. */
UCLASS(NotBlueprintable, Transient)
class ULimenGridBoundaryInventory : public ULimenGridInventoryComponent
{
	GENERATED_BODY()

public:
	/** Configures the grid dimensions and optional item database. */
	void Configure(const FIntVector2& InSize, ULimenGridItemDatabase* Database)
	{
		Size = InSize;
		ItemDatabase = Database;
	}
};