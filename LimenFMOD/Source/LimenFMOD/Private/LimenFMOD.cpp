// Copyright Epic Games, Inc. All Rights Reserved.

#include "LimenFMOD.h"

#define LOCTEXT_NAMESPACE "FLimenFMODModule"

/** Initializes module services after Unreal loads the module. */
void FLimenFMODModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
}

/** Releases module services before Unreal unloads the module. */
void FLimenFMODModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FLimenFMODModule, LimenFMOD)