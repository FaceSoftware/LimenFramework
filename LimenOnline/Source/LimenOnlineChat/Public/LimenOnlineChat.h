#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** @brief Module entry point for the Limen online chat integration. */
class FLimenOnlineChatModule : public IModuleInterface
{
public:
    /** @brief Initializes the online chat module. */
    virtual void StartupModule() override;
    /** @brief Shuts down the online chat module. */
    virtual void ShutdownModule() override;
};
