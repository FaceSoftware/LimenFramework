// Copyright Epic Games, Inc. All Rights Reserved.

/** @brief Implementation of the LimenCore module: shader directory mapping and automation test cleanup. */
#include "LimenCore.h"

#include "ShaderCore.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "RenderingThread.h"
#include "UObject/GarbageCollection.h"
#endif


#define LOCTEXT_NAMESPACE "FLimenCoreModule"

void FLimenCoreModule::StartupModule()
{
	const FString PluginShaderDir = FPaths::Combine(FPaths::ProjectPluginsDir(), TEXT("LimenFramework"), TEXT("LimenCore"), TEXT("Shaders"));
	AddShaderSourceDirectoryMapping(TEXT("/LimenCore"), PluginShaderDir);
#if WITH_DEV_AUTOMATION_TESTS
	AutomationCleanupHandle = FAutomationTestFramework::Get().OnTestEndEvent.AddLambda([](FAutomationTestBase* Test)
	{
		if (Test && Test->GetBeautifiedTestName().StartsWith(TEXT("Limen.")))
		{
			FlushRenderingCommands();
			CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
			FlushRenderingCommands();
		}
	});
#endif
}

void FLimenCoreModule::ShutdownModule()
{
#if WITH_DEV_AUTOMATION_TESTS
	FAutomationTestFramework::Get().OnTestEndEvent.Remove(AutomationCleanupHandle);
#endif
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FLimenCoreModule, LimenCore)