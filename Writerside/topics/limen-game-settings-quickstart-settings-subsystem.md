# Game Settings Subsystem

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
* **Required Setup:** enable the subsystem and list the settings you want. Use the Project Settings page for `ULimenGameSettingsDeveloperSettings` (settings section name `Limen - Game Settings`), or add this to `Config/DefaultLimen.ini`:
  ```ini
  [/Script/LimenGameSettings.LimenGameSettingsDeveloperSettings]
  bUseSubsystem=True
  bEnableSavesInEditor=True
  +SettingsList=/Script/LimenGameSettings.LimenCultureSetting
  +SettingsList=/Script/LimenGameSettings.LimenCameraShakeSetting
  +SettingsList=/Script/LimenGameSettings.LimenHintsSetting
  ```

<!-- TODO: verify the config specifiers of these properties in ULimenModularSettingsSubsystemDeveloperSettings, including which ini file the Project Settings editor writes to, and the category and title the page is shown under. -->

## Minimal C++ Integration

The example logs every setting the subsystem created.

### 1. Include the Required Headers

```cpp
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Subsystems/LimenGameSettingsSubsystem.h"
#include "UObject/UObjectHash.h"
```

### 2. Core Usage

```cpp
void LogGameSettings(const UObject* WorldContextObject)
{
    const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
    const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    const ULimenGameSettingsSubsystem* Subsystem = GameInstance
        ? GameInstance->GetSubsystem<ULimenGameSettingsSubsystem>()
        : nullptr;

    if (!Subsystem)
    {
        UE_LOG(LogTemp, Warning, TEXT("Game settings subsystem is not available."));
        return;
    }

    // The subsystem is the outer of every setting it creates.
    TArray<UObject*> Children;
    GetObjectsWithOuter(Subsystem, Children, false);

    for (const UObject* Child : Children)
    {
        if (Child->IsA<ULimenSetting>())
        {
            UE_LOG(LogTemp, Log, TEXT("Registered setting: %s"), *Child->GetClass()->GetName());
        }
    }
}
```

<!-- TODO: verify that ULimenModularSettingsSubsystem derives from UGameInstanceSubsystem. UGameInstance::GetSubsystem compiles only in that case. -->
<!-- TODO: verify whether ULimenModularSettingsSubsystem offers a public item lookup that should replace GetObjectsWithOuter. -->

<note>
The accessor above assumes a game instance subsystem. The base class is declared in <code>LimenModularSettings</code>, so confirm its type there before relying on this code.
</note>

## Verification

1. Add the three `SettingsList` entries shown above.
2. Play in editor and call `LogGameSettings(this)` from an actor's `BeginPlay`.
3. The log shows one `Registered setting:` line for each configured class.

## Common Pitfalls

* **Subsystem is null:** `bUseSubsystem` is off, or the base class refused creation.
* **A setting is missing:** its class is not in `SettingsList`, the entry is unset, or the class failed to load. Unset entries are skipped without a log message. An entry that fails to load, such as a renamed or deleted class, logs `Skipping setting class that failed to load` under `LogLimenGameSettings`.
* **Values not kept between editor sessions:** `bEnableSavesInEditor` is off.

## Next Steps

* [Architecture: Game Settings Subsystem](limen-game-settings-system-settings-subsystem.md)
* [`ULimenGameSettingsSubsystem` API Reference](limen-game-settings-api-ulimen-game-settings-subsystem.md)
* [Module Overview](limen-game-settings-overview.md)
