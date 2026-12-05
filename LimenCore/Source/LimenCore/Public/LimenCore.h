// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"


class LIMENCORE_API FLimenTypeRegistry
{
    
public:
	// This function generates a unique ID for every type, guaranteed 
	// to resolve to a single memory address across DLL boundaries.
	template<typename T>
	static uint32 GetTypeID()
	{
		static const uint32 ID = ++TypeCounter;
		return ID;
	}
	
private:
	inline static TAtomic<uint32> TypeCounter{0};
};

class FLimenCoreModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
#if WITH_DEV_AUTOMATION_TESTS
	FDelegateHandle AutomationCleanupHandle;
#endif
};
