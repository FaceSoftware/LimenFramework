#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FLimenModalsModule : public IModuleInterface
{
public:
    /** Initializes the modals module. */
    virtual void StartupModule() override;
    /** Shuts down the modals module. */
    virtual void ShutdownModule() override;
};
