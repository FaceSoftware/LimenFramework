// Copyright Face Software. All Rights Reserved.


#include "Subsystems/LimenGameSettingsSubsystem.h"

#include "Developer/LimenGameSettingsDeveloperSettings.h"


ULimenGameSettingsSubsystem::ULimenGameSettingsSubsystem()
{
	SaveDataName = TEXT("GameSettings");
}

bool ULimenGameSettingsSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer)) { return false; }
	
	auto* Settings = GetDefault<ULimenGameSettingsDeveloperSettings>();
	return Settings && Settings->bUseSubsystem;
}

#if WITH_EDITOR

bool ULimenGameSettingsSubsystem::UseStorageInEditor() const
{
	// return Super::UseStorageInEditor();
	
	auto* Settings = GetDefault<ULimenGameSettingsDeveloperSettings>();
	return Settings && Settings->bEnableSavesInEditor;
}

#endif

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
		
		ULimenSetting* NewSetting = NewObject<ULimenSetting>(this, SettingClass.LoadSynchronous());
		check(NewSetting != nullptr);
		NewSetting->InitializeSetting(this);
		AddItem(NewSetting);
	}
}
