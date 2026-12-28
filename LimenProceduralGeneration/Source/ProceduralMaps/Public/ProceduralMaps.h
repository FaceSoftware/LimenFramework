#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/** @brief Log category for the Limen procedural generation plugins. */
DECLARE_LOG_CATEGORY_EXTERN(LogLimenProceduralGeneration, Log, All);
inline DEFINE_LOG_CATEGORY(LogLimenProceduralGeneration);

/**
 * @brief Implementation of the ProceduralMaps module.
 */
class FProceduralMapsModule : public IModuleInterface
{
public:
    /** @brief Called when the module is loaded into memory. */
    virtual void StartupModule() override;
    /** @brief Called when the module is being unloaded. */
    virtual void ShutdownModule() override;
};
