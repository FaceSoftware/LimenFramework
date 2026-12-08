#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/**
 * @brief Main module interface for the LimenNotifications plugin.
 */
class FLimenNotificationsModule : public IModuleInterface
{
public:
    /** @brief Called when the notifications module is loaded. */
    virtual void StartupModule() override;
    /** @brief Called when the notifications module is unloaded. */
    virtual void ShutdownModule() override;
};
