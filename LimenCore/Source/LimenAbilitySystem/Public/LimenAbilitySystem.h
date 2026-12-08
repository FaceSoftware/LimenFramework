#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** Module entry point for the Limen ability-system plugin. */
class FLimenAbilitySystemModule : public IModuleInterface
{
public:
    /** Registers module services when the plugin starts. */
    virtual void StartupModule() override;
    /** Releases module services when the plugin shuts down. */
    virtual void ShutdownModule() override;
};
