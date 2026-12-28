#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** @brief Module interface for the LimenStorage plugin. */
class FLimenStorageModule : public IModuleInterface
{
public:
	/** @brief Initializes the storage module when loaded. */
    virtual void StartupModule() override;
	/** @brief Releases storage module resources before unload. */
    virtual void ShutdownModule() override;
};
