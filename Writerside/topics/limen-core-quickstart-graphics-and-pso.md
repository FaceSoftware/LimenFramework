# Graphics Settings and PSO Batching

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCore"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenCore" });
  ```
  The example also needs `Core`, `CoreUObject` and `Engine`.
- **Required Setup:** For PSO batching to have work to do, your project needs a bundled PSO cache as described in the Unreal Engine documentation.

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "BlueprintLibraries/LimenGraphicSettingsLibrary.h"
#include "PSO/LimenPSOCompiler.h"

#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
```

### 2. Core Usage

```cpp
void ApplyVideoOptions()
{
    if (!GEngine || !GEngine->GetGameUserSettings())
    {
        return;
    }

    // Pick a resolution reported by the display adapter.
    const TArray<FResolutionData> Resolutions = ULimenGraphicSettingsLibrary::GetSupportedResolutions();
    if (!Resolutions.IsEmpty())
    {
        ULimenGraphicSettingsLibrary::SetResolution(Resolutions.Last().ResolutionTextRepresentation);
    }

    ULimenGraphicSettingsLibrary::SetWindowMode(
        ULimenGraphicSettingsLibrary::GetWindowedFullscreenModeData().WindowModeTextRepresentation.ToString());

    // Overall preset first, then per-group overrides.
    ULimenGraphicSettingsLibrary::SetOverallQualityLevel(TEXT("High"));
    ULimenGraphicSettingsLibrary::SetShadowQuality(FQualityLevelData(EQualityLevel::Epic));

    ULimenGraphicSettingsLibrary::ApplyAllSettings();
    // In a real menu, do this only after the player accepts the new video mode.
    GEngine->GetGameUserSettings()->ConfirmVideoMode();
    ULimenGraphicSettingsLibrary::SaveAllSettings();
}

void EnterLoadingScreen()
{
    FLimenPSOCompiler::Get()->StartBatching(FLimenPSOCompiler::EContext::LoadingScreen);
}

void EnterMainMenu()
{
    FLimenPSOCompiler::Get()->StartBatching(FLimenPSOCompiler::EContext::UI);
}

void EnterGameplay()
{
    FLimenPSOCompiler::Get()->StartBatching(FLimenPSOCompiler::EContext::InGame);
    UE_LOG(LogTemp, Log, TEXT("PSO batching running: %d"),
        FLimenPSOCompiler::Get()->IsBatchingRunning() ? 1 : 0);
}
```

Call these from your own game code, for example from a settings widget and from your loading flow.

## Verification

* After `ApplyVideoOptions()`, the window changes and `GetShadowQuality().GetQualityLevel()` returns `Epic`.
* The values appear in the saved `GameUserSettings.ini`.
* `EnterGameplay()` logs `PSO batching running: 0`.
* After `EnterGameplay()`, call `EnterLoadingScreen()` again and confirm `IsBatchingRunning()` returns `true`. See the pause nesting note on the [architecture page](limen-core-system-graphics-and-pso.md).

Test window and resolution changes in a standalone or packaged build; Play In Editor does not reflect them reliably.

## Common Pitfalls

* **Forgetting to apply.** Setters do not take effect until `ApplyAllSettings()`.
* **Typos in window mode names** select fullscreen instead of failing.
* **`1920X1080` with an uppercase `X`** fails a `check` in `SetResolution`.
* **Unrecognized quality strings** are ignored by `SetOverallQualityLevel` without any log.
* **`Custom` appears in `GetAllQualityLevels()`.** Remove it from dropdowns.
* **`StartBatching(EContext::InGame)` pauses** batching.
* **`GetGlobalIlluminationQuality` is not static:**
  ```cpp
  const FQualityLevelData GI =
      GetMutableDefault<ULimenGraphicSettingsLibrary>()->GetGlobalIlluminationQuality();
  ```
* **Ray tracing toggle:** check `IsRaytracingSupported()` first, and do not assume a runtime change takes visual effect without testing it.

## Next Steps

* [Architecture: Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md)
