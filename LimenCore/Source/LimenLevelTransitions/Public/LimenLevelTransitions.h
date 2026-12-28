#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/**
 * @brief Implementation of the LimenLevelTransitions module.
 */
class FLimenLevelTransitionsModule : public IModuleInterface
{
public:
    /** @brief Called when the module is loaded; no startup work is required. */
    virtual void StartupModule() override;
    /** @brief Called when the module is unloaded; no shutdown work is required. */
    virtual void ShutdownModule() override;
};
