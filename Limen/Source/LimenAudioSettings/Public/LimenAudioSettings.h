#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Module implementation for the Limen audio settings plugin. */
class FLimenAudioSettingsModule : public IModuleInterface
{
public:
    /** Performs module startup initialization. */
    virtual void StartupModule() override;
    /** Performs module shutdown cleanup. */
    virtual void ShutdownModule() override;
};
