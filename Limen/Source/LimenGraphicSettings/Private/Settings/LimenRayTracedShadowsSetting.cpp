// Copyright © 2024 FaceSoftware. All rights reserved.


#include "Settings/LimenRayTracedShadowsSetting.h"

#include "RHIGlobals.h"
#include "Settings/LimenRayTracingSetting.h"
#include "Subsystems/LimenGraphicalSettingsSubsystem.h"

#define LOCTEXT_NAMESPACE "RayTracedShadowsSetting"


using namespace Limen::ModularSettings;


ULimenRayTracedShadowsSetting::ULimenRayTracedShadowsSetting()
{
	DevelopmentName = TEXT("setting_rtshadows");
	Category = LOCTEXT("Category", "Ray-Tracing");
	DisplayName = LOCTEXT("DisplayName", "Ray-Traced Shadows");
	Description = LOCTEXT("Description", "Enable or disable ray-traced shadows.");

	bCanEditOverride = true;
	
	DefaultSelectionId = GRHIGlobals.RayTracing.Supported ? EnabledEntry.Id : DisabledEntry.Id;
}

bool ULimenRayTracedShadowsSetting::CanEdit() const
{
	return Super::CanEdit() && bCanEditOverride;
}

void ULimenRayTracedShadowsSetting::SetDefaults()
{
	Super::SetDefaults();
	
	DefaultSelectionId = GRHIGlobals.RayTracing.Supported ? EnabledEntry.Id : DisabledEntry.Id;

	if (auto* RTSetting = GetOwnerSubsystem<ULimenGraphicalSettingsSubsystem>()->GetItem<ULimenRayTracingSetting>();
		RTSetting != nullptr)
	{
		RTSetting->OnSettingApplied.AddUObject(this, &ThisClass::RayTracingSettingApplied);
	}

	{
		const TConsoleSettingPtr EnabledSetting = MakeConsoleSetting<bool>(EnabledEntry.Id.ToString());
		EnabledSetting->AddCVar(TEXT("r.MegaLights.Allowed"), true);
		SettingCVars.Push(EnabledSetting);
	}
	{
		const TConsoleSettingPtr DisabledSetting = MakeConsoleSetting<bool>(DisabledEntry.Id.ToString());
		DisabledSetting->AddCVar(TEXT("r.MegaLights.Allowed"), false);
		SettingCVars.Push(DisabledSetting);
	}
}

void ULimenRayTracedShadowsSetting::ApplySettingImplementation(bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	
	const auto* ArrayElementPtr = SettingCVars.FindByPredicate([&] (const FConsoleSettingPtr& Test)
	{
		return Test->GetName() == GetCurrentValue().Id;
	});
	
	checkf(ArrayElementPtr, InvalidSelectionApplyAttemptMessage);
	(*ArrayElementPtr)->ApplyCVars();
}

void ULimenRayTracedShadowsSetting::RayTracingSettingApplied(const ULimenSetting* Setting)
{
	bCanEditOverride = true;

	const auto* RTSetting = CastChecked<ULimenRayTracingSetting>(Setting);
	
	SetNewValue(RTSetting->IsEnabled() ? DefaultSelectionId : DisabledEntry.Id);
	ApplySetting(false);
	
	bCanEditOverride = RTSetting->IsEnabled();
	OnSettingEditableStateChanged.Broadcast(this);
}


#undef LOCTEXT_NAMESPACE
