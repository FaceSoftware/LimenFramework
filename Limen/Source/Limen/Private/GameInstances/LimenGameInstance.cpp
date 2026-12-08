// Copyright Face Software. All Rights Reserved.


// Implementation of ULimenGameInstance: typed game instance lookup for the Limen game instance class.

#include "GameInstances/LimenGameInstance.h"

#if !UE_BUILD_SHIPPING

#include "BlueprintLibraries/LimenCoreStatics.h"

#endif

/**
 * @brief Returns the world's game instance as a ULimenGameInstance.
 * @param World World to query; an invalid world is safe to pass.
 * @return The Limen game instance, or nullptr if unavailable or of another type.
 */
ULimenGameInstance* ULimenGameInstance::GetGameInstance(UWorld* World)
{
	return GetGameInstance<ULimenGameInstance>(World);
}