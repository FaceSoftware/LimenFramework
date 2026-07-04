// Copyright © 2024 FaceSoftware. All rights reserved.


#include "Settings/LimenRayTracingSetting.h"

#include "RHIGlobals.h"
#include "BlueprintLibraries/LimenCoreStatics.h"

#define LOCTEXT_NAMESPACE "RayTracingSetting"

	
using namespace Limen::ModularSettings;


ULimenRayTracingSetting::ULimenRayTracingSetting() : Super()
{
	DevelopmentName = TEXT("setting_rt");
	Category = LOCTEXT("Category", "Ray-tracing");
	DisplayName = LOCTEXT("DisplayName", "Ray-tracing");
	Description = LOCTEXT("Description", "Enable or disable raytracing.");
	
	EnabledEntry.SettingEntryDescriptionText = LOCTEXT("EnabledEntryDescription",
	                                                   "Enables real-time ray-tracing for highly realistic lighting, shadows, and reflections. (Requires compatible hardware and may impact performance).");
	DisabledEntry.SettingEntryDescriptionText = LOCTEXT("DisabledEntryDescription",
	                                                    "Uses standard rendering techniques. Provides better performance at the cost of lighting realism.");
	
	PossibleSelections.Push(EnabledEntry);
	PossibleSelections.Push(DisabledEntry);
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
		const TConsoleSettingPtr Setting = MakeConsoleSetting<bool>(EnabledEntry.Id.ToString());
		Setting->AddCVar(TEXT("r.RayTracing"), false);
		SettingsCVars.Push(Setting);
	}
	
	DefaultSelectionId = GRHIGlobals.RayTracing.Supported ? EnabledEntry.Id : EnabledEntry.Id;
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
