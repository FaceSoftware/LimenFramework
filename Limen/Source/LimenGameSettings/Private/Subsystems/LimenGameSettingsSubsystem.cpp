// Copyright Face Software. All Rights Reserved.


#include "Subsystems/LimenGameSettingsSubsystem.h"

#include "Developer/LimenGameSettingsDeveloperSettings.h"

DEFINE_LOG_CATEGORY_STATIC(LogLimenGameSettings, Log, All);


/** Assigns the persistent storage name used for game settings. */
ULimenGameSettingsSubsystem::ULimenGameSettingsSubsystem()
{
	SaveDataName = TEXT("GameSettings");
}

/** Creates this subsystem only when enabled in its developer settings. */
bool ULimenGameSettingsSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer)) { return false; }
	
	auto* Settings = GetDefault<ULimenGameSettingsDeveloperSettings>();
	return Settings && Settings->bUseSubsystem;
}

#if WITH_EDITOR

/** Uses editor storage only when enabled in developer settings. */
bool ULimenGameSettingsSubsystem::UseStorageInEditor() const
{
	// return Super::UseStorageInEditor();
	
	auto* Settings = GetDefault<ULimenGameSettingsDeveloperSettings>();
	return Settings && Settings->bEnableSavesInEditor;
}

#endif

/** Instantiates and registers every configured, non-null settings class. */
void ULimenGameSettingsSubsystem::LoadDefaultSettingsList()
{
	// Super::LoadDefaultSettingsList();

	SubsystemSettings = GetDefault<ULimenGameSettingsDeveloperSettings>();
	for (const auto& SettingClass : SubsystemSettings->SettingsList)
	{
		if (SettingClass.IsNull())
		{
			// Don't crash the editor if the class is not set
			continue;
		}
		
		UClass* LoadedClass = SettingClass.LoadSynchronous();
		if (!LoadedClass)
		{
			UE_LOG(LogLimenGameSettings, Warning, TEXT("Skipping setting class that failed to load: %s"), *SettingClass.ToString());
			continue;
		}
		
		ULimenSetting* NewSetting = NewObject<ULimenSetting>(this, LoadedClass);
		check(NewSetting != nullptr);
		NewSetting->InitializeSetting(this);
		AddItem(NewSetting);
	}
}
