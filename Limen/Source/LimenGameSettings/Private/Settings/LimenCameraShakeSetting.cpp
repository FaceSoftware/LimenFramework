// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenCameraShakeSetting.h"

#include "Camera/CameraModifier_CameraShake.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"

#define LOCTEXT_NAMESPACE "CameraShakeSetting"


/** Configures display text and the engine camera-shake modifier class. */
ULimenCameraShakeSetting::ULimenCameraShakeSetting()
{
	
	DevelopmentName = TEXT("setting_camerashakes");
	Category = LOCTEXT("Category", "Gameplay");
	DisplayName = LOCTEXT("DisplayName", "Camera Shakes");
	Description = LOCTEXT("Description", "Whether or not to play camera shakes.");
	EnabledEntry.SettingEntryDescriptionText = LOCTEXT("EnabledEntryDescription", "Enables camera shakes globally.");
	DisabledEntry.SettingEntryDescriptionText = LOCTEXT("DisabledEntryDescription", "Disables camera shakes globally.");
	
	
	CameraShakeModifierClass = UCameraModifier_CameraShake::StaticClass();
}

/** Enables or disables the current player's camera-shake modifier if present. */
void ULimenCameraShakeSetting::ApplySettingImplementation(bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	
	check(CameraShakeModifierClass != nullptr)
	
	const ULimenModularSettingsSubsystem* Settings = GetOwnerSubsystem();
	if (!Settings) { return; }

	const APlayerController* PC = Settings->GetCurrentPlayerController();
	if (!PC || !PC->PlayerCameraManager) { return; }
	
	UCameraModifier* CameraShakeModifier = PC->PlayerCameraManager->FindCameraModifierByClass(CameraShakeModifierClass);
	if (!CameraShakeModifier) { return; }
	
	UnFormatSetting(GetCurrentValue()) ? CameraShakeModifier->EnableModifier() :
		CameraShakeModifier->DisableModifier(true);
}


#undef LOCTEXT_NAMESPACE
