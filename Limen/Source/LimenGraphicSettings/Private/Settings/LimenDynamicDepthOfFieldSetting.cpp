// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenDynamicDepthOfFieldSetting.h"

#include "EngineUtils.h"
#include "BlueprintLibraries/LimenCoreStatics.h"
#include "Components/LimenCameraComponent.h"
#include "GameFramework/Pawn.h"
#include "Subsystems/LimenGraphicalSettingsSubsystem.h"


#define LOCTEXT_NAMESPACE "DynamicDepthOfFieldSetting"


ULimenDynamicDepthOfFieldSetting::ULimenDynamicDepthOfFieldSetting() : Super()
{
	DevelopmentName = TEXT("setting_ddof");
	Category = LOCTEXT("Category", "Post Process FX");
	DisplayName = LOCTEXT("DisplayName", "Depth of Field");
	Description = LOCTEXT("Description", "Adds a level of realism by only focusing on the plane the camera is looking at.");
	EnabledEntry.SettingEntryDescriptionText = LOCTEXT("EnabledEntryDescription", "Enables dynamic depth of field.");
	DisabledEntry.SettingEntryDescriptionText = LOCTEXT("DisabledEntryDescription", "Disables dynamic depth of field.");
}

bool ULimenDynamicDepthOfFieldSetting::ShouldReApplyOnPawnChange() const
{
	// return Super::ShouldReApplyOnPawnChange();
	return true;
}

void ULimenDynamicDepthOfFieldSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);

	const APawn* Pawn = GetOwnerSubsystem()->GetCurrentPlayerControllerPawn();
	if (!Pawn) { return; }
	
	auto* CameraComponent = Pawn->GetComponentByClass<ULimenCameraComponent>();
	if (!CameraComponent) { return; }
	
	CameraComponent->SetDynamicDOFEnabled(GetCurrentValue() == EnabledEntry);
}


#undef LOCTEXT_NAMESPACE
