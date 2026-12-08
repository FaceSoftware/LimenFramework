#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Implements module startup and shutdown for widget support. */
class FLimenWidgetsModule : public IModuleInterface
{
public:
    /** Registers widget module services. */
    virtual void StartupModule() override;
    /** Releases widget module services. */
    virtual void ShutdownModule() override;
};
