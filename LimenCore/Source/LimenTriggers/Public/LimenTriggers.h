#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Implements module startup and shutdown for trigger support. */
class FLimenTriggersModule : public IModuleInterface
{
public:
    /** Registers trigger module services. */
    virtual void StartupModule() override;
    /** Releases trigger module services. */
    virtual void ShutdownModule() override;
};
