#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Module entry point for the game-settings feature. */
class FLimenGameSettingsModule : public IModuleInterface
{
public:
    /** Performs module startup. */
    virtual void StartupModule() override;
    /** Releases module resources during shutdown. */
    virtual void ShutdownModule() override;
};
