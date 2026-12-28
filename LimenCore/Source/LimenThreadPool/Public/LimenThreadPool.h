#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Implements startup and shutdown for the thread-pool module. */
class FLimenThreadPoolModule : public IModuleInterface
{
public:
    /** Initializes module services. */
    virtual void StartupModule() override;
    /** Releases module services. */
    virtual void ShutdownModule() override;
};
