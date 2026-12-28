// Copyright Epic Games, Inc. All Rights Reserved.

// Implementation of the Limen core plugin module.

#include "Limen.h"

#define LOCTEXT_NAMESPACE "FLimenModule"

/** @brief Performs Limen module initialization after the module is loaded. */
void FLimenModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
}

/** @brief Performs Limen module cleanup before the module is unloaded. */
void FLimenModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FLimenModule, Limen)