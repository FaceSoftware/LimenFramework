#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Implements module startup and shutdown for subtitle support. */
class FLimenSubtitlesModule : public IModuleInterface
{
public:
    /** Registers subtitle module services. */
    virtual void StartupModule() override;
    /** Releases subtitle module services. */
    virtual void ShutdownModule() override;
};
