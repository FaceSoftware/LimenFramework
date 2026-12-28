#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Implements module startup and shutdown for upgrade support. */
class FLimenUpgradesModule : public IModuleInterface
{
public:
    /** Registers upgrade module services. */
    virtual void StartupModule() override;
    /** Releases upgrade module services. */
    virtual void ShutdownModule() override;
};
