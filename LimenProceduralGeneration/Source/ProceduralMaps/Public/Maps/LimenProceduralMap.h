// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LimenProceduralMap.generated.h"

/**
 * @brief Base class for generated procedural map data.
 * Holds the payload produced by a ULimenMapAlgorithm for a single map instance;
 * concrete games derive from it to store their generated content.
 */
UCLASS(Abstract, NotBlueprintable, NotBlueprintType)
class PROCEDURALMAPS_API ULimenProceduralMap : public UObject
{
	GENERATED_BODY()
};
