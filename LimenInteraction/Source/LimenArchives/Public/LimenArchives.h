#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Module implementation for the archive feature. */
class FLimenArchivesModule : public IModuleInterface
{
public:
    /** Initializes the archive module. */
    virtual void StartupModule() override;
    /** Shuts down the archive module. */
    virtual void ShutdownModule() override;
};
