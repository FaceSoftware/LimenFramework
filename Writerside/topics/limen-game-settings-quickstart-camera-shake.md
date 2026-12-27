# Camera Shakes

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
    * `SettingsList` contains the camera shake setting:
      ```ini
      [/Script/LimenGameSettings.LimenGameSettingsDeveloperSettings]
      bUseSubsystem=True
      +SettingsList=/Script/LimenGameSettings.LimenCameraShakeSetting
      ```
    * Your player camera manager has a modifier of the configured class (by default `UCameraModifier_CameraShake`).

## Minimal C++ Integration

Apply the stored preference once the local player controller and its camera manager exist.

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
#include "Settings/LimenCameraShakeSetting.h"
#include "Subsystems/LimenGameSettingsSubsystem.h"
#include "UObject/UObjectHash.h"

void AMyPlayerController::BeginPlay()
{
    Super::BeginPlay();

    if (!IsLocalController()) { return; }

    const UGameInstance* GameInstance = GetGameInstance();
    const ULimenGameSettingsSubsystem* Subsystem = GameInstance
        ? GameInstance->GetSubsystem<ULimenGameSettingsSubsystem>()
        : nullptr;
    if (!Subsystem) { return; }

    TArray<UObject*> Children;
    GetObjectsWithOuter(Subsystem, Children, false);
    for (UObject* Child : Children)
    {
        if (ULimenCameraShakeSetting* Setting = Cast<ULimenCameraShakeSetting>(Child))
        {
            Setting->ApplySetting();
        }
    }
}
```

<!-- TODO: verify that the subsystem is a UGameInstanceSubsystem and whether the base class offers a public item lookup. -->
<!-- TODO: verify that ApplySetting reapplies an unchanged value. -->

### Optional: Use a Custom Shake Modifier

```cpp
// MyCameraShakeModifier.h
#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier_CameraShake.h"
#include "MyCameraShakeModifier.generated.h"

UCLASS()
class UMyCameraShakeModifier : public UCameraModifier_CameraShake
{
    GENERATED_BODY()
};
```

```cpp
// MyCameraShakeSetting.h
#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenCameraShakeSetting.h"
#include "MyCameraShakeSetting.generated.h"

UCLASS()
class UMyCameraShakeSetting : public ULimenCameraShakeSetting
{
    GENERATED_BODY()

public:
    UMyCameraShakeSetting();
};
```

```cpp
// MyCameraShakeSetting.cpp
#include "MyCameraShakeSetting.h"

#include "MyCameraShakeModifier.h"

UMyCameraShakeSetting::UMyCameraShakeSetting()
{
    CameraShakeModifierClass = UMyCameraShakeModifier::StaticClass();
}
```

List `MyCameraShakeSetting` in `SettingsList` instead of `LimenCameraShakeSetting`, and make your camera manager use `UMyCameraShakeModifier`.

## Verification

1. Disable **Camera Shakes** in your settings menu.
2. Trigger a camera shake. The view stays still.
3. `PlayerCameraManager->FindCameraModifierByClass(...)` for the configured class returns a modifier whose `IsDisabled()` is `true`.

## Common Pitfalls

* **Nothing happens:** there is no player controller, camera manager, or matching modifier yet. The setting returns silently in each case.
* **Shakes come back after map travel:** the new camera manager has a new modifier. Apply the setting again, as the example does.
* **Custom camera manager ignores the toggle:** `CameraShakeModifierClass` does not match the modifier class in use.

## Next Steps

* [Architecture: Camera Shakes](limen-game-settings-system-camera-shake.md)
* [`ULimenCameraShakeSetting` API Reference](limen-game-settings-api-ulimen-camera-shake-setting.md)
* [Module Overview](limen-game-settings-overview.md)
