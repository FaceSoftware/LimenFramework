// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/**
 * @brief Implementation of the LimenProceduralGeneration plugin module.
 */
class FLimenProceduralGenerationModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation; called when the module is loaded into memory. */
	virtual void StartupModule() override;
	/** IModuleInterface implementation; called when the module is being unloaded. */
	virtual void ShutdownModule() override;
};
