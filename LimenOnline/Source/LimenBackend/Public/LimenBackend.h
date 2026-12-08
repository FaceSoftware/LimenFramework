#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** @brief Module entry point for the Limen backend integration. */
class FLimenBackendModule : public IModuleInterface
{
public:
    /** @brief Initializes the backend module. */
    virtual void StartupModule() override;
    /** @brief Shuts down the backend module. */
    virtual void ShutdownModule() override;
};
