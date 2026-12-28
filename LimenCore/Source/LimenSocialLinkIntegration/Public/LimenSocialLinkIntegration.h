#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** @brief Module interface for the LimenSocialLinkIntegration plugin. */
class FLimenSocialLinkIntegrationModule : public IModuleInterface
{
public:
    /** @brief Initializes the social-link integration module when loaded. */
    virtual void StartupModule() override;
    /** @brief Releases social-link integration resources before unload. */
    virtual void ShutdownModule() override;
};
