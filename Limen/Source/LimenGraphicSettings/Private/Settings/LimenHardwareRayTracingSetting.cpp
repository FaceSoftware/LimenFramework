// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenHardwareRayTracingSetting.h"

#include "RHIGlobals.h"
#include "HAL/IConsoleManager.h"
#include "Settings/LimenGlobalIlluminationSetting.h"
#include "Settings/LimenRayTracingSetting.h"
#include "Subsystems/LimenGraphicalSettingsSubsystem.h"

#define LOCTEXT_NAMESPACE "HardwareRayTracingSetting"

using namespace Limen::ModularSettings;


ULimenHardwareRayTracingSetting::ULimenHardwareRayTracingSetting()
{
	DevelopmentName = TEXT("setting_lumenhrt");
	Category = LOCTEXT("Category", "Ray-tracing");
	DisplayName = LOCTEXT("DisplayName", "Lumen Raytracing Method");
	Description = LOCTEXT("Description", "Whether hardware or software raytracing should be used for Lumen global illumination.");

	bCanEditOverride = false;

	const FSelectionSettingEntry HardwareEntry(LOCTEXT("HRTEntry", "Hardware"), LOCTEXT("HRTEntryDescription",
		                                           "Uses dedicated hardware to trace rays against actual geometry. Delivers the highest quality global illumination but requires a compatible graphics card."));
	const FSelectionSettingEntry SoftwareEntry(LOCTEXT("SRTEntry", "Software"), LOCTEXT("SRTEntryDescription",
		                                           "Uses software-based tracing against simplified models. Offers high-quality lighting that runs on a wider range of hardware."));
	
	NoneEntry = FSelectionSettingEntry(LOCTEXT("NoneEntry", "Disabled"), LOCTEXT("NoneEntryDescription",
		                                   "Lumen global illumination is currently disabled or another lighting system is active."));
	
	PossibleSelections.Push(SoftwareEntry);
	PossibleSelections.Push(HardwareEntry);
	
	HardwareEntryId = SoftwareEntry.Id;
	SoftwareEntryId = HardwareEntry.Id;
}

bool ULimenHardwareRayTracingSetting::CanEdit() const
{
	IConsoleManager& ConsoleManager = IConsoleManager::Get();
	const IConsoleVariable* RTVar = ConsoleManager.FindConsoleVariable(TEXT("r.RayTracing"));
	checkf(RTVar, TEXT("Failed to find RayTracing console variable. Has it changed?"))
	
	return Super::CanEdit() && bCanEditOverride && (RTVar ? RTVar->GetBool() : true);
}

void ULimenHardwareRayTracingSetting::SetDefaults()
{
	ULimenSelectionSetting::SetDefaults();
	
	DefaultSelectionId = GRHIGlobals.RayTracing.Supported ? HardwareEntryId : SoftwareEntryId;
	
	{
		TConsoleSettingPtr HRT = MakeConsoleSetting<bool>(HardwareEntryId.ToString());
		HRT->AddCVar(TEXT("r.Lumen.HardwareRayTracing"), true);
		SettingsCVars.Push(HRT);
	}
	{
		TConsoleSettingPtr SRT = MakeConsoleSetting<bool>(SoftwareEntryId.ToString());
		SRT->AddCVar(TEXT("r.Lumen.HardwareRayTracing"), false);
		SettingsCVars.Push(SRT);
	}

	RTSetting = GetOwnerSubsystem<ULimenGraphicalSettingsSubsystem>()->GetItem<ULimenRayTracingSetting>();
	if (RTSetting.IsValid())
	{
		RTSetting->OnSettingApplied.AddUObject(this, &ThisClass::RayTracingSettingApplied);
		RayTracingSettingApplied(RTSetting.Get());
	}
	GISetting = GetOwnerSubsystem<ULimenGraphicalSettingsSubsystem>()->GetItem<ULimenGlobalIlluminationSetting>();
	if (GISetting.IsValid())
	{
		GISetting->OnSettingApplied.AddUObject(this, &ThisClass::GlobalIlluminationSettingApplied);
		GlobalIlluminationSettingApplied(GISetting.Get());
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
	
	if (!RTSetting->IsEnabled())
	{
		if (GISetting.IsValid())
		{
			if (GISetting->GetAppliedGlobalIlluminationMethod() != EDynamicGlobalIlluminationMethod::Lumen)
			{
				// If lumen is NOT selected, it means that software and hardware entries no longer make sense
				PossibleSelections.AddUnique(NoneEntry);
				SetNewValue(NoneEntry);
				ApplySetting();
			}
		}
		
		SetNewValue(SoftwareEntryId);
		ApplySetting(false);
	}

	ResolveCanEdit();
}

void ULimenHardwareRayTracingSetting::GlobalIlluminationSettingApplied(const ULimenSetting* Setting)
{
	check(GISetting.IsValid())
	
	// Override to allow internal logic
	bCanEditOverride = true;
	
	const FName NewValueId = ResolveNewValue();
	
	if (NewValueId == NoneEntry)
	{
		if (!PossibleSelections.Contains(NoneEntry))
		{
			PossibleSelections.Push(NoneEntry);
			OnSettingPossibleValuesUpdated.Broadcast(this);
		}
	}
	else if (PossibleSelections.Remove(NoneEntry) > 0)
	{
		OnSettingPossibleValuesUpdated.Broadcast(this);
	}
	
	SetNewValue(NewValueId);
	ApplySetting();
	
	ResolveCanEdit();
}

FName ULimenHardwareRayTracingSetting::ResolveNewValue() const
{
	if (GISetting->GetAppliedGlobalIlluminationMethod() == EDynamicGlobalIlluminationMethod::Lumen)
	{
		/// If lumen was selected, it means that the None entry no longer makes sense so we need to set a new
		/// significant value.
		if (GetAppliedValue().Id == NoneEntry.Id)
		{
			if (!RTSetting.IsValid() || RTSetting->IsEnabled()) { return DefaultSelectionId; }
			return SoftwareEntryId;
		}
	}
	
	return NoneEntry.Id;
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
	
	if (bCanEditOverride != bCanEdit)
	{
		bCanEditOverride = bCanEdit;
		OnSettingEditableStateChanged.Broadcast(this);
	}
	
	return bCanEditOverride;
}


#undef LOCTEXT_NAMESPACE
