#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Module entry point for Limen graphic settings functionality. */
class FLimenGraphicSettingsModule : public IModuleInterface
{
public:
    /** Initializes the module after it has been loaded. */
    virtual void StartupModule() override;

    /** Releases module resources immediately before it is unloaded. */
    virtual void ShutdownModule() override;
};
