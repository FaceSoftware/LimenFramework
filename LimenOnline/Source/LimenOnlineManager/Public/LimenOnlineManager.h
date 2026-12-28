#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** @brief Module entry point for the Limen online manager integration. */
class FLimenOnlineManagerModule : public IModuleInterface
{
public:
    /** @brief Initializes the online manager module. */
    virtual void StartupModule() override;
    /** @brief Shuts down the online manager module. */
    virtual void ShutdownModule() override;
};
