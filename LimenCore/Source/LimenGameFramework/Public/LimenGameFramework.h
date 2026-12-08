#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Module lifecycle implementation for LimenGameFramework. */
class FLimenGameFrameworkModule : public IModuleInterface
{
public:
    /** Performs module startup initialization. */
    virtual void StartupModule() override;
    /** Releases module resources during shutdown. */
    virtual void ShutdownModule() override;
};
