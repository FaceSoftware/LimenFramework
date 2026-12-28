// Copyright © FaceSoftware. All rights reserved.


#include "Settings/LimenGlobalIlluminationSetting.h"

#include "Subsystems/LimenGraphicalSettingsSubsystem.h"


#define LOCTEXT_NAMESPACE "GlobalIlluminationSetting"


ULimenGlobalIlluminationSetting::ULimenGlobalIlluminationSetting()
{
	DevelopmentName = TEXT("setting_gimode");
	Category = LOCTEXT("Category", "Graphics");
	DisplayName = LOCTEXT("DisplayName", "Global Illumination");
	Description = LOCTEXT("Description", "Global illumination improves indirect lighting fidelity by calculating extra light bounces.");
	
	PossibleSelections.Reserve(4);
	PossibleSelections.Push(FSelectionSettingEntry(LOCTEXT("LumenEntryName", "Lumen"), LOCTEXT("LumenEntryDescription", "Lumen is a fully dynamic global illumination system that is designed for next-generation hardware.")));
	PossibleSelections.Push(FSelectionSettingEntry(LOCTEXT("ScreenSpaceEntryName", "Screen-Space"), LOCTEXT("ScreenSpaceEntryDescription", "Screen Space Global Illumination is aims to create natural-looking lighting by adding indirect lighting to objects within the screen view.")));
	PossibleSelections.Push(FSelectionSettingEntry(LOCTEXT("DisabledEntryName", "Disabled"), LOCTEXT("DisabledEntryDescription", "Disables dynamic global illumination.")));
	
	DefaultSelectionId = PossibleSelections[0].Id;
	
	LumenEntryId = PossibleSelections[0].Id;
	ScreenSpaceEntryId = PossibleSelections[1].Id;
	DisabledEntryId = PossibleSelections[2].Id;
}

void ULimenGlobalIlluminationSetting::SetDefaults()
{
	Super::SetDefaults();
	
	if (auto* Subsystem = GetOwnerSubsystem<ULimenGraphicalSettingsSubsystem>())
	{
		Subsystem->OnPostProcessSettingEvaluate.AddUObject(this, &ThisClass::PostProcessSettingEvaluate);
	}
}

EDynamicGlobalIlluminationMethod::Type ULimenGlobalIlluminationSetting::GetAppliedGlobalIlluminationMethod() const
{
	const FName AppliedValueId = GetAppliedValue().Id;
	
	if (AppliedValueId == LumenEntryId) { return EDynamicGlobalIlluminationMethod::Lumen; }
	if (AppliedValueId == ScreenSpaceEntryId) { return EDynamicGlobalIlluminationMethod::ScreenSpace; }
	
	check(AppliedValueId == DisabledEntryId)	
	return EDynamicGlobalIlluminationMethod::None;
}

void ULimenGlobalIlluminationSetting::PostProcessSettingEvaluate(FPostProcessSettings& Settings)
{
	const FSelectionSettingEntry AppliedValue = GetAppliedValue();
	check(PossibleSelections.FindByKey(AppliedValue) != nullptr)

	Settings.bOverride_DynamicGlobalIlluminationMethod = true;
	
	EDynamicGlobalIlluminationMethod::Type Method = EDynamicGlobalIlluminationMethod::None;
	
	if (AppliedValue == LumenEntryId)
	{
		Method = EDynamicGlobalIlluminationMethod::Lumen;
	}
	else if (AppliedValue == ScreenSpaceEntryId)
	{
		Method = EDynamicGlobalIlluminationMethod::ScreenSpace;
	}
	else
	{
		check(AppliedValue == DisabledEntryId)
	}
	
	Settings.DynamicGlobalIlluminationMethod = Method;
}


#undef LOCTEXT_NAMESPACE
