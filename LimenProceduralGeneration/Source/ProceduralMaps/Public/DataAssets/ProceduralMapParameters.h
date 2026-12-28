// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ProceduralMapParameters.generated.h"

class ULimenMapAlgorithm;
class ALimenProceduralMapManager;

/**
 * @brief Data asset describing how a procedural map is generated and managed.
 * Selects the generation algorithm class and the manager class used for built maps.
 */
UCLASS()
class PROCEDURALMAPS_API UProceduralMapParameters : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @return Class of the map manager spawned when the map is built. */
	virtual TSubclassOf<ALimenProceduralMapManager> GetManagerClass() const;
	/** @return Class of the algorithm used to generate the map. */
	virtual TSubclassOf<ULimenMapAlgorithm> GetGenerationAlgorithm() const;

protected:
};
