# Settings Subsystem

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "DeveloperSettings", "LimenModularSettings", "LimenStorage" });
  ```
- **Setting classes:** This example uses the classes from the [Setting Types Quick Start](limen-modular-settings-quickstart-setting-types.md).
- **Required Setup:** After compiling, open **Project Settings, Game, My Settings**, enable **Use Subsystem**, and add your classes to **Settings List**. The equivalent `Config/DefaultLimen.ini` entry, for a game module named `MyGame`, is:
  ```ini
  [/Script/MyGame.MySettingsDeveloperSettings]
  bUseSubsystem=True
  bEnableSavesInEditor=True
  +SettingsList=/Script/MyGame.MyFrameRateLimitSetting
  +SettingsList=/Script/MyGame.MyShadowQualitySetting
  +SettingsList=/Script/MyGame.MyVSyncSetting
  ```

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "Developer/LimenModularSettingsSubsystemDeveloperSettings.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"
```

### 2. Core Usage

`MySettingsSubsystem.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Developer/LimenModularSettingsSubsystemDeveloperSettings.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"
#include "MySettingsSubsystem.generated.h"

UCLASS(Config="Limen", DefaultConfig)
class UMySettingsDeveloperSettings : public ULimenModularSettingsSubsystemDeveloperSettings
{
	GENERATED_BODY()

public:
	UMySettingsDeveloperSettings()
	{
		SectionName = TEXT("My Settings");
	}
};

UCLASS()
class UMySettingsSubsystem : public ULimenModularSettingsSubsystem
{
	GENERATED_BODY()

public:
	UMySettingsSubsystem();
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual bool UseStorageInEditor() const override;

protected:
	virtual void LoadDefaultSettingsList() override;
};
```

`MySettingsSubsystem.cpp`:

```cpp
#include "MySettingsSubsystem.h"

UMySettingsSubsystem::UMySettingsSubsystem()
{
	// Inherited from the LimenStorage base class. Keep it unique per subsystem.
	SaveDataName = TEXT("MySettings");
}

bool UMySettingsSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return Super::ShouldCreateSubsystem(Outer)
		&& GetDefault<UMySettingsDeveloperSettings>()->bUseSubsystem;
}

bool UMySettingsSubsystem::UseStorageInEditor() const
{
#if WITH_EDITORONLY_DATA
	return GetDefault<UMySettingsDeveloperSettings>()->bEnableSavesInEditor;
#else
	return false;
#endif
}

void UMySettingsSubsystem::LoadDefaultSettingsList()
{
	for (const TSoftClassPtr<ULimenSetting>& SoftClass : GetDefault<UMySettingsDeveloperSettings>()->SettingsList)
	{
		UClass* SettingClass = SoftClass.LoadSynchronous();
		if (!SettingClass || SettingClass->HasAnyClassFlags(CLASS_Abstract))
		{
			UE_LOG(LogTemp, Warning, TEXT("Skipping invalid setting entry '%s'"), *SoftClass.ToString());
			continue;
		}

		ULimenSetting* Setting = NewObject<ULimenSetting>(this, SettingClass);
		Setting->InitializeSetting(this);
		AddItem(Setting);
	}
}
```

`SaveDataName` belongs to the `LimenStorage` base class, not to this module. Check it against the `LimenStorage` version you build with.

<!-- TODO: verify SaveDataName against LimenStorage; it is not declared in LimenModularSettings -->

### 3. Use the subsystem from a player controller

`MyPlayerController.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MyPlayerController.generated.h"

class ULimenSetting;

UCLASS()
class AMyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	UFUNCTION(Exec)
	void SetFrameRateLimit(float NewLimit);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	class UMySettingsSubsystem* GetSettingsSubsystem() const;
	void HandleSettingApplied(const ULimenSetting* Setting);

	FDelegateHandle SettingAppliedHandle;
};
```

`MyPlayerController.cpp`:

```cpp
#include "MyPlayerController.h"

#include "Engine/LocalPlayer.h"
#include "MySettings.h"
#include "MySettingsSubsystem.h"

UMySettingsSubsystem* AMyPlayerController::GetSettingsSubsystem() const
{
	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	return LocalPlayer ? LocalPlayer->GetSubsystem<UMySettingsSubsystem>() : nullptr;
}

void AMyPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (UMySettingsSubsystem* Subsystem = GetSettingsSubsystem())
	{
		// Despite its name, the subsystem delegate fires when a setting is applied.
		SettingAppliedHandle = Subsystem->OnSettingUpdated.AddUObject(this, &ThisClass::HandleSettingApplied);
	}
}

void AMyPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UMySettingsSubsystem* Subsystem = GetSettingsSubsystem())
	{
		Subsystem->OnSettingUpdated.Remove(SettingAppliedHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void AMyPlayerController::SetFrameRateLimit(const float NewLimit)
{
	UMySettingsSubsystem* Subsystem = GetSettingsSubsystem();
	if (!Subsystem) { return; }

	if (UMyFrameRateLimitSetting* Setting = Subsystem->GetSetting<UMyFrameRateLimitSetting>())
	{
		if (Setting->SetNewValue(NewLimit))
		{
			Setting->ApplySetting(true);
		}
	}
}

void AMyPlayerController::HandleSettingApplied(const ULimenSetting* Setting)
{
	UE_LOG(LogTemp, Log, TEXT("Setting applied: %s"), *GetNameSafe(Setting));
}
```

To restore defaults, call `Subsystem->ResetAllToDefault()` or `Subsystem->ResetSettingToDefault(UMyFrameRateLimitSetting::StaticClass())`.

### 4. Optional: use the listener component

`ULimenModularSettingListener` can replace the direct binding. It can also filter by setting and subsystem class through its **Settings To Listen** property. Add it to the controller:

```cpp
// MyPlayerController.h, inside the class. Forward-declare ULimenModularSettingListener above it.
UPROPERTY(VisibleAnywhere)
TObjectPtr<ULimenModularSettingListener> SettingListener;

AMyPlayerController();
```

```cpp
// MyPlayerController.cpp
#include "Components/LimenModularSettingListener.h"

AMyPlayerController::AMyPlayerController()
{
	SettingListener = CreateDefaultSubobject<ULimenModularSettingListener>(TEXT("SettingListener"));
}

// In BeginPlay, instead of binding to the subsystem:
if (IsLocalController())
{
	SettingListener->OnSettingUpdated.AddUObject(this, &ThisClass::HandleSettingApplied);
	SettingListener->Activate();
}
```

## Verification

1. Start the game. The log shows `Initialized setting ...` for each entry in the list.
2. Enter `SetFrameRateLimit 90` in the console. The log shows `Setting applied: ...`, and `t.MaxFPS` reports `90`.
3. Restart. With storage active (a packaged build, or `bEnableSavesInEditor=True`), `t.MaxFPS` is `90` again.
4. Enter `SetFrameRateLimit 1000`. It is rejected with an error in the log, and nothing is applied.

## Common Pitfalls

* **Lookup returns `nullptr`:** `bUseSubsystem` is `false`, the process is a dedicated server, or the controller has no local player.
* **`GetSetting` returns `nullptr`:** The class is not in `SettingsList`, or it was skipped as invalid. Check the log.
* **Developer settings have no effect:** The base class never reads them. Your overrides must.
* **Nothing is saved in PIE:** Enable `bEnableSavesInEditor`.
* **Delegate does not fire on edits:** The subsystem delegate fires on apply only.
* **Value not restored after possession changes:** Return `true` from `ShouldReApplyOnPawnChange` or `ShouldReApplyOnPlayerControllerChange` in the setting. Reapplying pushes the applied value and keeps pending edits.
* **Listener component receives nothing:** It was not activated, the controller had no local player at activation, or a **Settings To Listen** entry is missing its setting or subsystem class.
* **Creating settings too late:** Add them in `LoadDefaultSettingsList`. Items added later are not saved on apply.
* **Subclassing your subsystem:** Unreal creates every non-abstract subsystem class, so a subclass of `UMySettingsSubsystem` would run next to it with the same save name. Mark the parent `Abstract` if you derive from it.

## Next Steps
* [Architecture: Settings Subsystem](limen-modular-settings-system-settings-subsystem.md)
* [`ULimenModularSettingsSubsystem` API Reference](limen-modular-settings-api-ulimen-modular-settings-subsystem.md)
* [Settings Widgets](limen-modular-settings-quickstart-settings-widgets.md)
* [Setting Types](limen-modular-settings-quickstart-setting-types.md)
