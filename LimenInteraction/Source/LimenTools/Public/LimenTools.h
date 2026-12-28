// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Module implementation for the tools feature. */
class FLimenToolsModule : public IModuleInterface
{
public:

	/** Initializes the tools module. */
	virtual void StartupModule() override;
	/** Shuts down the tools module. */
	virtual void ShutdownModule() override;
};
