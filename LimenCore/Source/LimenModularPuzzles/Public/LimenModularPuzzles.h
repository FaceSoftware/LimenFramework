#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** @brief Module interface for LimenModularPuzzles. */
class FLimenModularPuzzlesModule : public IModuleInterface
{
public:
    /** @brief Initializes the module. */
    virtual void StartupModule() override;
    /** @brief Shuts down the module. */
    virtual void ShutdownModule() override;
};
