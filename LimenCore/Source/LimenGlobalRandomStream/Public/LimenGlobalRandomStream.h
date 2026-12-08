#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** @brief Module implementation for the global random stream feature. */
class FLimenGlobalRandomStreamModule : public IModuleInterface
{
public:
    /** @brief Called when the module is loaded. */
    virtual void StartupModule() override;
    /** @brief Called when the module is unloaded. */
    virtual void ShutdownModule() override;
};
