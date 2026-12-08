#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** @brief Module interface for LimenModularSettings. */
class FLimenModularSettingsModule : public IModuleInterface
{
public:
    /** @brief Initializes the module. */
    virtual void StartupModule() override;
    /** @brief Shuts down the module. */
    virtual void ShutdownModule() override;
};
