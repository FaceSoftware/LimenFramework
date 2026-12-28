// Copyright Epic Games, Inc. All Rights Reserved.

// Implementation of the LimenProceduralGeneration plugin module.

#include "LimenProceduralGeneration.h"

#define LOCTEXT_NAMESPACE "FLimenProceduralGenerationModule"

void FLimenProceduralGenerationModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
}

void FLimenProceduralGenerationModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FLimenProceduralGenerationModule, LimenProceduralGeneration)