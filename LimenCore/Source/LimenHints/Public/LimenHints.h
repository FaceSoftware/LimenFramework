#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** @brief Module implementation for the gameplay hints feature. */
class FLimenHintsModule : public IModuleInterface
{
public:
    /** @brief Called when the module is loaded. */
    virtual void StartupModule() override;
    /** @brief Called when the module is unloaded. */
    virtual void ShutdownModule() override;
};
