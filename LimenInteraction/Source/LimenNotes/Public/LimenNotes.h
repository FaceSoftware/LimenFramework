#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Module implementation for the notes feature. */
class FLimenNotesModule : public IModuleInterface
{
public:
    /** Initializes the notes module. */
    virtual void StartupModule() override;
    /** Shuts down the notes module. */
    virtual void ShutdownModule() override;
};
