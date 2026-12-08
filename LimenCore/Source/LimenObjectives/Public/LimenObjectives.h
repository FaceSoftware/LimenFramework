// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** @brief Module interface for the LimenObjectives plugin. */
class FLimenObjectivesModule : public IModuleInterface
{
public:

	/** @brief Initializes the objectives module when loaded. */
	virtual void StartupModule() override;
	/** @brief Releases objectives module resources before unload. */
	virtual void ShutdownModule() override;
};
