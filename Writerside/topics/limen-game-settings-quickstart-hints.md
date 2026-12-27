# Tutorial Messages

## Prerequisites

* **Plugin:** `Limen` enabled in your `.uproject` or `.uplugin`.
* **Module Dependency:** add these modules to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine",
      "LimenGameSettings", "LimenModularSettings"
  });
  ```
* **Required Setup:**
    * The [Game Settings Subsystem](limen-game-settings-quickstart-settings-subsystem.md) is enabled.
    * `SettingsList` contains the hints setting:
      ```ini
      [/Script/LimenGameSettings.LimenGameSettingsDeveloperSettings]
      bUseSubsystem=True
      +SettingsList=/Script/LimenGameSettings.LimenHintsSetting
      ```
    * The map's game mode derives from `ALimenGameModeBase` and provides an `ALimenHintsManager`.

<!-- TODO: verify how a hints manager is registered with ALimenGameModeBase. -->

## Minimal C++ Integration

Apply the stored preference once the game mode and its managers exist. This example runs it from the player controller on standalone games and listen-server hosts.

### 1. Include the Required Headers

```cpp
// MyPlayerController.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MyPlayerController.generated.h"

UCLASS()
class AMyPlayerController : public APlayerController
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;
};
```

### 2. Core Usage

```cpp
// MyPlayerController.cpp
#include "MyPlayerController.h"

#include "Engine/GameInstance.h"
#include "Settings/LimenHintsSetting.h"
#include "Subsystems/LimenGameSettingsSubsystem.h"
#include "UObject/UObjectHash.h"

void AMyPlayerController::BeginPlay()
{
    Super::BeginPlay();

    // The setting reaches the manager through the authority game mode.
    if (!IsLocalController() || !HasAuthority()) { return; }

    const UGameInstance* GameInstance = GetGameInstance();
    const ULimenGameSettingsSubsystem* Subsystem = GameInstance
        ? GameInstance->GetSubsystem<ULimenGameSettingsSubsystem>()
        : nullptr;
    if (!Subsystem) { return; }

    TArray<UObject*> Children;
    GetObjectsWithOuter(Subsystem, Children, false);
    for (UObject* Child : Children)
    {
        if (ULimenHintsSetting* Setting = Cast<ULimenHintsSetting>(Child))
        {
            Setting->ApplySetting();
        }
    }
}
```

<!-- TODO: verify that the subsystem is a UGameInstanceSubsystem and whether the base class offers a public item lookup. -->
<!-- TODO: verify that ApplySetting reapplies an unchanged value. -->

## Verification

1. Disable **Tutorial Messages** in your settings menu during a standalone game.
2. Request a hint through your hints manager. It is not displayed.
3. Enable the setting and request a hint again. It is displayed.

## Common Pitfalls

* **Toggle has no effect:** the game mode is not an `ALimenGameModeBase`, or it has no manager of `HintsManagerClass`. The setting returns silently.
* **Toggle has no effect on a client:** this is expected from the current implementation, because clients have no game mode.
* **Nothing happens in a test or tool:** the setting has no world, so it returns silently. Apply it on instances owned by the subsystem while a game is running.
* **Applied too early:** if the game mode cannot return the hints manager yet, the setting returns without retrying. Apply it again after the manager exists.
* **Preference is lost after map travel:** apply the setting again in the new world, as the example does.

## Next Steps

* [Architecture: Tutorial Messages](limen-game-settings-system-hints.md)
* [`ULimenHintsSetting` API Reference](limen-game-settings-api-ulimen-hints-setting.md)
* [Module Overview](limen-game-settings-overview.md)
