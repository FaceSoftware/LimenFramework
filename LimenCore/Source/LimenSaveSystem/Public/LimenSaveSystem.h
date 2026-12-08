// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** @brief Module interface for the LimenSaveSystem plugin. */
class FLimenSaveSystemModule : public IModuleInterface
{
public:

	/** @brief Initializes the save-system module when loaded. */
	virtual void StartupModule() override;
	/** @brief Releases save-system module resources before unload. */
	virtual void ShutdownModule() override;
};
