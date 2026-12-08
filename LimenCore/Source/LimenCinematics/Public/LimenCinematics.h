#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Module interface for the Limen cinematics runtime. */
class FLimenCinematicsModule : public IModuleInterface
{
public:
    /** Initializes the cinematics module. */
    virtual void StartupModule() override;
    /** Shuts down the cinematics module. */
    virtual void ShutdownModule() override;
};
