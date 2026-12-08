#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Module implementation for the Limen mirrors plugin. */
class FLimenMirrorsModule : public IModuleInterface
{
public:
    /** Registers module-level mirror services on startup. */
    virtual void StartupModule() override;
    /** Releases module-level mirror services on shutdown. */
    virtual void ShutdownModule() override;
};
