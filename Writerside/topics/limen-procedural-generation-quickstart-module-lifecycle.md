# Module Lifecycle

## Prerequisites

- **Plugin:** Enable `LimenProceduralGeneration` in your `.uproject` or `.uplugin`:
  ```json
  "Plugins": [
      {
          "Name": "LimenProceduralGeneration",
          "Enabled": true
      }
  ]
  ```
  Its descriptor requires the `LimenCore` plugin, so make that plugin available to your project too.
- **Module Dependency:** Add `LimenProceduralGeneration` and the engine modules used directly by this example to your target module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
  PrivateDependencyModuleNames.AddRange(new string[] { "LimenProceduralGeneration" });
  ```
- **Required Setup:** None. No Gameplay Tags, Project Settings, Data Assets, or INI entries are read by the module.

This quick start shows how to confirm that the module is linked and loaded. The module currently has no procedural generation API to call.

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "LimenProceduralGeneration.h"
```

### 2. Core Usage

The example assumes a game module named `MyGame`.

`ProceduralGenerationModuleCheck.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProceduralGenerationModuleCheck.generated.h"

UCLASS()
class MYGAME_API AProceduralGenerationModuleCheck : public AActor
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;
};
```

`ProceduralGenerationModuleCheck.cpp`:

```cpp
#include "ProceduralGenerationModuleCheck.h"
#include "LimenProceduralGeneration.h"

void AProceduralGenerationModuleCheck::BeginPlay()
{
    Super::BeginPlay();

    const FLimenProceduralGenerationModule* Module =
        FModuleManager::LoadModulePtr<FLimenProceduralGenerationModule>(TEXT("LimenProceduralGeneration"));

    if (!Module)
    {
        UE_LOG(LogTemp, Warning, TEXT("LimenProceduralGeneration could not be loaded."));
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("LimenProceduralGeneration is loaded."));
}
```

`LoadModulePtr` returns the existing instance if the module is already loaded, which is the normal case during gameplay. To query without attempting a load, use `FModuleManager::Get().IsModuleLoaded(TEXT("LimenProceduralGeneration"))`.

## Verification

Place an `AProceduralGenerationModuleCheck` in a level and start Play In Editor. The Output Log shows `LimenProceduralGeneration is loaded.` The message comes from the example, not from the module, which logs nothing.

## Common Pitfalls

* Expecting generation features: the module contains only its load and unload hooks, and both are empty.
* Expecting other modules of the plugin: a dependency on `LimenProceduralGeneration` does not bring in any of them. List each module you use in your own `.Build.cs`.
* Relying on transitive dependencies: `CoreUObject`, `Engine`, `Slate`, `SlateCore`, and `LimenCore` are private dependencies and are not re-exported.
* Assuming early availability: the module loads in the `Default` phase. Code that runs in an earlier loading phase cannot assume it is already loaded.
* Calling `StartupModule()` or `ShutdownModule()` yourself: the module manager owns the module lifecycle.

## Next Steps

* [Architecture: Module Lifecycle](limen-procedural-generation-system-module-lifecycle.md)
* [Module Overview](limen-procedural-generation-module-overview.md)
