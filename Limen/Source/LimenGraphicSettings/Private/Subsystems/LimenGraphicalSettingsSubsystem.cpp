// Copyright Face Software. All Rights Reserved.


#include "Subsystems/LimenGraphicalSettingsSubsystem.h"

#include "Developer/LimenGraphicalSettingsDeveloperSettings.h"
#include "LogMacros/LimenLogMacros.h"
#include "Settings/LimenSetting.h"


// Sets the save-data identifier used for graphical settings.
ULimenGraphicalSettingsSubsystem::ULimenGraphicalSettingsSubsystem()
{
	SaveDataName = TEXT("GraphicSettings");
}

// Creates this subsystem only when enabled in graphical-settings developer settings.
bool ULimenGraphicalSettingsSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer)) { return false; }

	const auto* Settings = GetDefault<ULimenGraphicalSettingsDeveloperSettings>();
	return Settings && Settings->bUseSubsystem;
}

// Attaches the configured camera modifier and broadcasts the controller change.
void ULimenGraphicalSettingsSubsystem::PlayerControllerChanged(APlayerController* NewPlayerController)
{
	Super::PlayerControllerChanged(NewPlayerController);
	
	if (!NewPlayerController) { return; }

	if (APlayerCameraManager* CameraManager = NewPlayerController->PlayerCameraManager.Get();
		ensureAlways(CameraManager != nullptr))
	{
		if (SubsystemSettings.IsValid() && ensureAlways(!SubsystemSettings->CameraModifierClass.IsNull()))
		{
			auto* Modifier = CameraManager->AddNewCameraModifier(SubsystemSettings->CameraModifierClass.LoadSynchronous());
			CameraModifier = CastChecked<ULimenGraphicalSettingsCameraModifier>(Modifier);
			CameraModifier->BindSubsystem(this);
		}
	}
	
	OnPlayerControllerChanged.Broadcast(NewPlayerController);
}

#if WITH_EDITOR

// Uses the developer setting to determine whether editor saves are enabled.
bool ULimenGraphicalSettingsSubsystem::UseStorageInEditor() const
{
	// return Super::UseStorageInEditor();
	
	auto* Settings = GetDefault<ULimenGraphicalSettingsDeveloperSettings>();
	return Settings && Settings->bEnableSavesInEditor;
}

#endif

// Returns the camera modifier currently attached to the active player camera.
ULimenGraphicalSettingsCameraModifier* ULimenGraphicalSettingsSubsystem::GetCameraModifier() const
{
	return CameraModifier.Get();
}

// Loads configured setting classes and initializes each created setting.
void ULimenGraphicalSettingsSubsystem::LoadDefaultSettingsList()
{
	// Super::LoadDefaultSettingsList();

	SubsystemSettings = GetDefault<ULimenGraphicalSettingsDeveloperSettings>();
	for (const TSoftClassPtr<ULimenSetting>& SettingClass : SubsystemSettings->SettingsList)
	{
		if (!ensureAlways(!SettingClass.IsNull()))
		{
			// Don't crash the editor if the class is not set
			continue;
		}

		LIMEN_LOG(LogLimen, Log, this, TEXT("Loading setting: %s"), *SettingClass.ToSoftObjectPath().ToString());
		
		UClass* LoadedClass = SettingClass.LoadSynchronous();
		if (!ensureAlwaysMsgf(LoadedClass != nullptr, TEXT("Failed to load setting class: %s"), *SettingClass.ToSoftObjectPath().ToString()))
		{
			continue;
		}

		ULimenSetting* NewSetting = NewObject<ULimenSetting>(this, LoadedClass);
		check(NewSetting != nullptr);
		AddItem(NewSetting);
	}
	
	for (ULimenSetting* Setting : GetItems<ULimenSetting>())
	{
		Setting->InitializeSetting(this);
	}
}
