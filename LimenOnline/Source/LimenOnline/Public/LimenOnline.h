// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"

/** @brief Module entry point for shared Limen online functionality. */
class FLimenOnlineModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	/** @brief Initializes the shared online module. */
	virtual void StartupModule() override;
	/** @brief Shuts down the shared online module. */
	virtual void ShutdownModule() override;
};
