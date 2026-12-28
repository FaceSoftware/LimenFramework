#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/**
 * @brief Implementation of the ProceduralMesh module.
 */
class FProceduralMeshModule : public IModuleInterface
{
public:
    /** @brief Called when the module is loaded into memory. */
    virtual void StartupModule() override;
    /** @brief Called when the module is being unloaded. */
    virtual void ShutdownModule() override;
};
