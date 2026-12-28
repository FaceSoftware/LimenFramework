// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"


/**
 * @brief Registry that assigns a unique, stable ID to every C++ type across DLL boundaries.
 */
class LIMENCORE_API FLimenTypeRegistry
{
    
public:
	/**
	 * @brief Returns the unique ID assigned to type T, generating it on first use.
	 * The ID is guaranteed to resolve to a single memory address across DLL boundaries.
	 * @tparam T The type to identify.
	 * @return Unique type identity for T (never zero).
	 */
	template<typename T>
	static uint32 GetTypeID()
	{
		static const uint32 ID = ++TypeCounter;
		return ID;
	}
	
private:
	/** @brief Atomic counter used to hand out unique type IDs. */
	inline static TAtomic<uint32> TypeCounter{0};
};

/** @brief Main module of the LimenCore plugin. */
class FLimenCoreModule : public IModuleInterface
{
public:

	/** @brief Maps the plugin shader directory and registers post-automation-test cleanup (dev builds). */
	virtual void StartupModule() override;
	/** @brief Removes the automation test cleanup delegate registered at startup. */
	virtual void ShutdownModule() override;

private:
#if WITH_DEV_AUTOMATION_TESTS
	/** @brief Handle to the OnTestEndEvent delegate used for post-test cleanup. */
	FDelegateHandle AutomationCleanupHandle;
#endif
};
