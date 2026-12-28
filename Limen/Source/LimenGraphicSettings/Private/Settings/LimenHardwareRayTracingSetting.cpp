// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenHardwareRayTracingSetting.h"

#include "RHIGlobals.h"
#include "Settings/LimenGlobalIlluminationSetting.h"
#include "Settings/LimenRayTracingSetting.h"
#include "Subsystems/LimenGraphicalSettingsSubsystem.h"

#define LOCTEXT_NAMESPACE "HardwareRayTracingSetting"


using namespace Limen::ModularSettings;


ULimenHardwareRayTracingSetting::ULimenHardwareRayTracingSetting()
{
	DevelopmentName = TEXT("setting_lumenhrt");
	Category = LOCTEXT("Category", "Ray-Tracing");
	DisplayName = LOCTEXT("DisplayName", "Lumen Ray-Tracing");
	Description = LOCTEXT("Description", "Whether hardware or software ray-tracing should be used for Lumen global illumination.");

	bCanEditOverride = true;

	const FSelectionSettingEntry HardwareEntry(LOCTEXT("HRTEntry", "Hardware"), LOCTEXT("HRTEntryDescription",
		                                           "Uses dedicated hardware to trace rays against actual geometry. Delivers the highest quality global illumination but requires a compatible graphics card."));
	const FSelectionSettingEntry SoftwareEntry(LOCTEXT("SRTEntry", "Software"), LOCTEXT("SRTEntryDescription",
		                                           "Uses software-based tracing against simplified models. Offers high-quality lighting that runs on a wider range of hardware."));
	
	NoneEntry = FSelectionSettingEntry(LOCTEXT("NoneEntry", "Disabled"), LOCTEXT("NoneEntryDescription",
		                                   "Lumen global illumination is currently disabled or another lighting system is active."));
	
	PossibleSelections.Push(SoftwareEntry);
	PossibleSelections.Push(HardwareEntry);
	
	HardwareEntryId = HardwareEntry.Id;
	SoftwareEntryId = SoftwareEntry.Id;
	
	DefaultSelectionId = GRHIGlobals.RayTracing.Supported ? HardwareEntryId : SoftwareEntryId;
}

bool ULimenHardwareRayTracingSetting::CanEdit() const
{
	return Super::CanEdit() && bCanEditOverride;
}

void ULimenHardwareRayTracingSetting::SetDefaults()
{
	ULimenSelectionSetting::SetDefaults();
	
	DefaultSelectionId = GRHIGlobals.RayTracing.Supported ? HardwareEntryId : SoftwareEntryId;
	
	{
		const TConsoleSettingPtr HRT = MakeConsoleSetting<bool>(HardwareEntryId.ToString());
		HRT->AddCVar(TEXT("r.Lumen.HardwareRayTracing"), true);
		SettingsCVars.Push(HRT);
	}
	{
		const TConsoleSettingPtr SRT = MakeConsoleSetting<bool>(SoftwareEntryId.ToString());
		SRT->AddCVar(TEXT("r.Lumen.HardwareRayTracing"), false);
		SettingsCVars.Push(SRT);
	}

	RTSetting = GetOwnerSubsystem<ULimenGraphicalSettingsSubsystem>()->GetItem<ULimenRayTracingSetting>();
	if (RTSetting.IsValid())
	{
		RTSetting->OnSettingApplied.AddUObject(this, &ThisClass::RayTracingSettingApplied);
	}
	GISetting = GetOwnerSubsystem<ULimenGraphicalSettingsSubsystem>()->GetItem<ULimenGlobalIlluminationSetting>();
	if (GISetting.IsValid())
	{
		GISetting->OnSettingApplied.AddUObject(this, &ThisClass::GlobalIlluminationSettingApplied);
	}
}

void ULimenHardwareRayTracingSetting::ApplySettingImplementation(bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	
	const FConsoleSettingPtr* ArrayElementPtr = SettingsCVars.FindByPredicate([&] (const FConsoleSettingPtr& Test)
	{
		return Test->GetName() == GetCurrentValue().Id;
	});
	
	checkf(ArrayElementPtr != nullptr, InvalidSelectionApplyAttemptMessage)
	(*ArrayElementPtr)->ApplyCVars();
}

void ULimenHardwareRayTracingSetting::RayTracingSettingApplied(const ULimenSetting* Setting)
{
	check(RTSetting.IsValid())
	
	// Override to allow internal logic
	bCanEditOverride = true;
	
	if (GISetting.IsValid())
	{
		if (GISetting->GetAppliedGlobalIlluminationMethod() == EDynamicGlobalIlluminationMethod::Lumen)
		{
			// If lumen is selected, we can remove the None entry and set a relevant value (the default value is used here)
			if (PossibleSelections.Remove(NoneEntry) > 0)
			{
				SetNewValue(RTSetting->IsEnabled() ? DefaultSelectionId : SoftwareEntryId);
			}
		}
		else
		{
			// If lumen is NOT selected, it means that software and hardware entries no longer make sense
			PossibleSelections.AddUnique(NoneEntry);
			SetNewValue(NoneEntry);			
		}
	}
	else
	{
		SetNewValue(RTSetting->IsEnabled() ? DefaultSelectionId : SoftwareEntryId);
	}
	
	ApplySetting();
	ResolveCanEdit();
}

void ULimenHardwareRayTracingSetting::GlobalIlluminationSettingApplied(const ULimenSetting* Setting)
{
	check(GISetting.IsValid())
	
	// Override to allow internal logic
	bCanEditOverride = true;
	
	if (GISetting->GetAppliedGlobalIlluminationMethod() == EDynamicGlobalIlluminationMethod::Lumen)
	{
		// If lumen is selected, we can remove the None entry and set a relevant value (the default value is used here)
		if (PossibleSelections.Remove(NoneEntry) > 0)
		{
			const bool bShouldUseDefaultSelection = !RTSetting.IsValid() || RTSetting->IsEnabled();
			SetNewValue(bShouldUseDefaultSelection ? DefaultSelectionId : SoftwareEntryId);
		}
	}
	else
	{
		// If lumen is NOT selected, it means that software and hardware entries no longer make sense
		PossibleSelections.AddUnique(NoneEntry);
		SetNewValue(NoneEntry);
	}
	
	ApplySetting();
	ResolveCanEdit();
}

bool ULimenHardwareRayTracingSetting::ResolveCanEdit()
{
	if (!RTSetting.IsValid() && !GISetting.IsValid()) { return true; }
	
	bool bCanEdit = false;
	if (RTSetting.IsValid())
	{
		bCanEdit |= RTSetting->IsEnabled();
	}
	if (GISetting.IsValid())
	{
		bCanEdit |= GISetting->GetAppliedGlobalIlluminationMethod() == EDynamicGlobalIlluminationMethod::Lumen;
	}
	
	bCanEditOverride = bCanEdit;
	OnSettingEditableStateChanged.Broadcast(this);
	
	return bCanEditOverride;
}


#undef LOCTEXT_NAMESPACE
