#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Implements startup and shutdown hooks for the key-bind settings module. */
class FLimenKeyBindSettingsModule : public IModuleInterface
{
public:
    /** Initializes the key-bind settings module after loading. */
    virtual void StartupModule() override;
    /** Cleans up the key-bind settings module before unloading. */
    virtual void ShutdownModule() override;
};
