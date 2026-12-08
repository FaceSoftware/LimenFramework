#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Module entry point for the Limen game-map functionality. */
class FLimenGameMapModule : public IModuleInterface
{
public:
    /** Initializes the game-map module. */
    virtual void StartupModule() override;
    /** Shuts down the game-map module. */
    virtual void ShutdownModule() override;
};
