// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/**
 * @brief Implementation of the Limen core plugin module.
 */
class FLimenModule : public IModuleInterface
{
public:

	/**
	 * @brief Initializes the Limen module after it has been loaded.
	 */
	virtual void StartupModule() override;
	/**
	 * @brief Cleans up the Limen module before it is unloaded.
	 */
	virtual void ShutdownModule() override;
};
