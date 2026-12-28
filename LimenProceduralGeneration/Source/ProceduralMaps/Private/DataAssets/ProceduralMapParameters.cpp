// Copyright Face Software. All Rights Reserved.


// Implementation of UProceduralMapParameters: default manager and algorithm class selection.

#include "DataAssets/ProceduralMapParameters.h"

#include "Managers/LimenProceduralMapManager.h"
#include "MapBuildAlgorithms/LimenMapAlgorithm.h"


/** @brief Returns the default procedural map manager class. */
TSubclassOf<ALimenProceduralMapManager> UProceduralMapParameters::GetManagerClass() const
{
	return ALimenProceduralMapManager::StaticClass();
}

/** @brief Returns the default map generation algorithm class. */
TSubclassOf<ULimenMapAlgorithm> UProceduralMapParameters::GetGenerationAlgorithm() const
{
	return ULimenMapAlgorithm::StaticClass();
}
