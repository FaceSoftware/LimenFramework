// Copyright © 2024 FaceSoftware. All rights reserved.


#include "Settings/LimenRayTracingSetting.h"

#include "RHIGlobals.h"
#include "BlueprintLibraries/LimenCoreStatics.h"

#define LOCTEXT_NAMESPACE "RayTracingSetting"

	
using namespace Limen::ModularSettings;


ULimenRayTracingSetting::ULimenRayTracingSetting() : Super()
{
	DevelopmentName = TEXT("setting_rt");
	Category = LOCTEXT("Category", "Ray-Tracing");
	DisplayName = LOCTEXT("DisplayName", "Ray-Tracing");
	Description = LOCTEXT("Description", "Enable or disable ray-tracing.");
	
	EnabledEntry.SettingEntryDescriptionText = LOCTEXT("EnabledEntryDescription",
	                                                   "Enables real-time raytracing for highly realistic lighting, shadows, and reflections. (Requires compatible hardware and may impact performance).");
	DisabledEntry.SettingEntryDescriptionText = LOCTEXT("DisabledEntryDescription",
	                                                    "Uses standard rendering techniques. Provides better performance at the cost of lighting realism.");
	
	DefaultSelectionId = GRHIGlobals.RayTracing.Supported ? EnabledEntry.Id : DisabledEntry.Id;
}

bool ULimenRayTracingSetting::CanEdit() const
{
	return Super::CanEdit() && GRHIGlobals.RayTracing.Supported;
}

void ULimenRayTracingSetting::SetDefaults()
{
	ULimenSelectionSetting::SetDefaults();
	
	{
		const TConsoleSettingPtr Setting = MakeConsoleSetting<bool>(EnabledEntry.Id.ToString());
		Setting->AddCVar(TEXT("r.RayTracing"), true);
		SettingsCVars.Push(Setting);
	}
	{
		const TConsoleSettingPtr Setting = MakeConsoleSetting<bool>(DisabledEntry.Id.ToString());
		Setting->AddCVar(TEXT("r.RayTracing"), false);
		SettingsCVars.Push(Setting);
	}
	
	DefaultSelectionId = GRHIGlobals.RayTracing.Supported ? EnabledEntry.Id : DisabledEntry.Id;
}

void ULimenRayTracingSetting::ApplySettingImplementation(bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);

	const FConsoleSettingPtr* ArrayElementPtr = SettingsCVars.FindByPredicate([&] (const FConsoleSettingPtr& Test)
	{
		return Test->GetName() == GetCurrentValue().Id;
	});
	
	checkf(ArrayElementPtr != nullptr, InvalidSelectionApplyAttemptMessage)
	(*ArrayElementPtr)->ApplyCVars();
}


#undef LOCTEXT_NAMESPACE
