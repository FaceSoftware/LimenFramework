#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Module entry point for the LimenWeapons runtime module. */
class FLimenWeaponsModule : public IModuleInterface
{
public:
    /** Registers module startup behavior. */
    virtual void StartupModule() override;
    /** Releases module resources during shutdown. */
    virtual void ShutdownModule() override;
};
