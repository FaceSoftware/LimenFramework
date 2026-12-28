// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"

/** Registers the Limen FMOD module with Unreal's module lifecycle. */
class FLimenFMODModule : public IModuleInterface
{
public:

	/** Performs initialization after the Limen FMOD module is loaded. */
	virtual void StartupModule() override;
	/** Performs cleanup before the Limen FMOD module is unloaded. */
	virtual void ShutdownModule() override;
};
