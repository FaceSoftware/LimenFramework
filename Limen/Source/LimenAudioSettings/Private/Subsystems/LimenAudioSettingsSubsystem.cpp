// Copyright Face Software. All Rights Reserved.


#include "Subsystems/LimenAudioSettingsSubsystem.h"

#include "Developer/LimenAudioDeveloperSettings.h"


ULimenAudioSettingsSubsystem::ULimenAudioSettingsSubsystem()
{
	SaveDataName = TEXT("AudioSettings");
}

bool ULimenAudioSettingsSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer)) { return false; }
	
	auto* Settings = GetDefault<ULimenAudioDeveloperSettings>();
	return Settings && Settings->bUseSubsystem;
}

#if WITH_EDITOR

bool ULimenAudioSettingsSubsystem::UseStorageInEditor() const
{
	// return Super::UseStorageInEditor();
	
	auto* Settings = GetDefault<ULimenAudioDeveloperSettings>();
	return Settings && Settings->bEnableSavesInEditor;
}

#endif

void ULimenAudioSettingsSubsystem::LoadDefaultSettingsList()
{
	// Super::LoadDefaultSettingsList();

	SubsystemSettings = GetDefault<ULimenAudioDeveloperSettings>();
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
