// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Implements startup and shutdown for the Limen Interaction module. */
class FLimenInteractionModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	/** Initializes the Limen Interaction module. */
	virtual void StartupModule() override;
	/** Shuts down the Limen Interaction module. */
	virtual void ShutdownModule() override;
};
