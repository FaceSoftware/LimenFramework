# Runtime Foundations

## Prerequisites

- **Plugin:** Enable `Limen` in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `Limen` and the engine modules used directly by this example to your target module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Limen", "Core", "CoreUObject", "Engine" });
  ```
  `Limen` lists `Core`, `CoreUObject`, and `Engine` as public dependencies, so they are also propagated to your module. Listing them is still recommended because your code uses them directly.
- **Required Setup:** The `Limen.uplugin` descriptor declares `EnhancedInput`, `LimenInteraction`, `LimenCore`, `LimenProceduralGeneration`, and `FMODStudio` as enabled, required plugin dependencies; make those plugins available to the project when enabling Limen. In **Project Settings > Maps & Modes**, set **Game Instance Class** to `ULimenGameInstance` or to a project class derived from it. The lookup helper does not configure this setting.

  The equivalent `Config/DefaultEngine.ini` entry for the class in the example below, in a module named `MyGame`, is:
  ```ini
  [/Script/EngineSettings.GameMapsSettings]
  GameInstanceClass=/Script/MyGame.MyGameInstance
  ```

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "GameInstances/LimenGameInstance.h"
```

### 2. Core Usage

The example assumes a game module named `MyGame`. First, derive your Game Instance from the Limen base class.

`MyGameInstance.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameInstances/LimenGameInstance.h"
#include "MyGameInstance.generated.h"

UCLASS()
class MYGAME_API UMyGameInstance : public ULimenGameInstance
{
    GENERATED_BODY()

public:
    void AddSessionScore(int32 Amount) { SessionScore += Amount; }
    int32 GetSessionScore() const { return SessionScore; }

private:
    int32 SessionScore = 0;
};
```

Then resolve it from any code that has a world.

`ScorePickup.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ScorePickup.generated.h"

UCLASS()
class MYGAME_API AScorePickup : public AActor
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;
};
```

`ScorePickup.cpp`:

```cpp
#include "ScorePickup.h"
#include "Engine/World.h"
#include "MyGameInstance.h"

void AScorePickup::BeginPlay()
{
    Super::BeginPlay();

    UMyGameInstance* GameInstance = ULimenGameInstance::GetGameInstance<UMyGameInstance>(GetWorld());
    if (!GameInstance)
    {
        UE_LOG(LogTemp, Warning, TEXT("UMyGameInstance is not available in this world."));
        return;
    }

    GameInstance->AddSessionScore(1);
    UE_LOG(LogTemp, Log, TEXT("Session score: %d"), GameInstance->GetSessionScore());
}
```

If you only need the Limen base type, call the non-template overload, `ULimenGameInstance::GetGameInstance(GetWorld())`. The template also accepts a class that derives directly from `UGameInstance`.

## Verification

Place an `AScorePickup` in a level and start Play In Editor. The Output Log shows `Session score: 1`. The warning instead means the configured Game Instance class is not `UMyGameInstance` or a subclass of it.

You can also run the module's automation test, `Limen.GameInstance.ContextAndTypeIsolation`. It checks that a null world, a world without an instance, and a world with an unrelated `UGameInstance` return `nullptr`; it also verifies identity for the generic base-type lookup and successful Limen-specific lookup. The test needs Unreal Engine 5.5 or later to compile.

<!-- BUG: LimenGameInstanceTests.cpp uses EAutomationTestFlags_ApplicationContextMask (UE 5.5+), which does not compile on the UE 5.3 named in Limen.uplugin -->

## Common Pitfalls

* A valid world does not guarantee that its instance is a `ULimenGameInstance`. Configure the project to use that class or a subclass before using the Limen-specific overload.
* The helper returns `nullptr` for missing, invalid, or mismatched objects; check the result before dereferencing it.
* `UMyGameInstance::GetGameInstance(World)` without a template argument returns `ULimenGameInstance*`, not `UMyGameInstance*`. Pass the type as the template argument.
* `GetWorld()` can return `nullptr`, for example on a class default object. The helper handles this, but the result is `nullptr`.
* Editor worlds that are not running a game have no Game Instance, so editor-time code receives `nullptr`.
* These are C++ static methods, not Blueprint-callable functions. Retrieve the world in Blueprint through project-specific code if Blueprint access is required.
* The helper only looks up an instance; it does not create one, retain it, or change the project's Game Instance setting.

## Next Steps

* [Architecture: Runtime Foundations](limen-system-runtime-foundations.md)
* [`ULimenGameInstance` API Reference](limen-api-ulimen-game-instance.md)