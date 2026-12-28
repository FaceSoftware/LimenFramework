#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** @brief Module entry point for the Limen Credits plugin. */
class FLimenCreditsModule : public IModuleInterface
{
public:
    /** @brief Initializes the module when it is loaded. */
    virtual void StartupModule() override;
    /** @brief Releases module resources before it is unloaded. */
    virtual void ShutdownModule() override;
};
