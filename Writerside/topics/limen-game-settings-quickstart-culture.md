# Display Language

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
    * `SettingsList` contains the culture setting:
      ```ini
      [/Script/LimenGameSettings.LimenGameSettingsDeveloperSettings]
      bUseSubsystem=True
      +SettingsList=/Script/LimenGameSettings.LimenCultureSetting
      ```
    * The project has compiled game localization for each language you want to offer, and those cultures are included in packaging.

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Settings/LimenCultureSetting.h"
#include "Subsystems/LimenGameSettingsSubsystem.h"
#include "UObject/UObjectHash.h"
```

### 2. Core Usage

```cpp
namespace
{
    ULimenCultureSetting* FindCultureSetting(const UObject* WorldContextObject)
    {
        const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
        const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
        const ULimenGameSettingsSubsystem* Subsystem = GameInstance
            ? GameInstance->GetSubsystem<ULimenGameSettingsSubsystem>()
            : nullptr;
        if (!Subsystem) { return nullptr; }

        TArray<UObject*> Children;
        GetObjectsWithOuter(Subsystem, Children, false);
        for (UObject* Child : Children)
        {
            if (ULimenCultureSetting* Setting = Cast<ULimenCultureSetting>(Child)) { return Setting; }
        }
        return nullptr;
    }
}

void LogDisplayLanguages(const UObject* WorldContextObject)
{
    ULimenCultureSetting* Setting = FindCultureSetting(WorldContextObject);
    if (!Setting) { return; }

    for (const FSelectionSettingEntry& Entry : Setting->GetSettingValues())
    {
        UE_LOG(LogTemp, Log, TEXT("%s: %s"), *Entry.Id.ToString(), *Entry.SettingEntryDisplayText.ToString());
    }
}

bool SetDisplayLanguage(const UObject* WorldContextObject, const FName CultureName)
{
    ULimenCultureSetting* Setting = FindCultureSetting(WorldContextObject);
    if (!Setting || !Setting->SetNewValue(CultureName)) { return false; }

    Setting->ApplySetting();
    return true;
}
```

<!-- TODO: verify that the subsystem is a UGameInstanceSubsystem and whether the base class offers a public item lookup. -->
<!-- TODO: verify whether SetNewValue or ApplySetting also saves the value. -->

## Verification

* `LogDisplayLanguages` prints one line per localized culture.
* After `SetDisplayLanguage(this, TEXT("fr"))` returns `true` in a project localized into French, `FInternationalization::Get().GetCurrentCulture()->GetName()` is `fr`.
* Run the automation tests `Limen.Settings.Culture.Defaults` and `LimenIntegration.Settings.Culture.RuntimeApply`.

## Common Pitfalls

* **Only one language is listed:** game localization is not compiled or not packaged.
* **`SetDisplayLanguage` returns `false`:** the subsystem or setting is missing, or the id is not one of the listed choices.
* **The editor language changes while testing:** the culture is process-wide. If the editor keeps the test language after play-in-editor, switch it back.
* **"Reset to default" is not your project's native language:** the default is the culture that was current when the setting built its list.

## Next Steps

* [Architecture: Display Language](limen-game-settings-system-culture.md)
* [`ULimenCultureSetting` API Reference](limen-game-settings-api-ulimen-culture-setting.md)
* [Module Overview](limen-game-settings-overview.md)
