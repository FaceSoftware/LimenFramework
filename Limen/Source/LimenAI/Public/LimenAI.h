#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Module implementation for the Limen AI plugin. */
class FLimenAIModule : public IModuleInterface
{
public:
    /** Performs module startup initialization. */
    virtual void StartupModule() override;
    /** Performs module shutdown cleanup. */
    virtual void ShutdownModule() override;
};
