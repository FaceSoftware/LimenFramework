// Copyright FaceSoftware. All rights reserved.


#include "Settings/LimenDynamicAudioRangeCompressionSetting.h"

#include "FMODBlueprintStatics.h"
#include "FMODStudioModule.h"
#include "Modules/ModuleManager.h"


#define LOCTEXT_NAMESPACE "DynamicAudioRangeCompressionSetting" 


ULimenDynamicAudioRangeCompressionSetting::ULimenDynamicAudioRangeCompressionSetting()
{
	Category = LOCTEXT("Category", "General");
	DisplayName = LOCTEXT("DisplayName", "Audio Range");
	Description = LOCTEXT("Description", "Audio range type.");
	
	FMODParameter = TEXT("PA_DynamicRangeCompression");
	
	FSelectionSettingEntry Normal(LOCTEXT("NormalSelection", "Normal"), LOCTEXT("NormalSelectionDescription", "Normal audio range."));
	Normal.Id = TEXT("0");
	
	FSelectionSettingEntry Low(LOCTEXT("LowSelection", "Night Mode"), LOCTEXT("LowSelectionDescription", "Low audio range between loud and silent sounds."));
	Low.Id = TEXT("1");
	
	NormalOptionDisplayId = Normal.Id;
	LowOptionDisplayId = Low.Id;
	
	DefaultSelectionId = Normal.Id;
	
	PossibleSelections.Push(Normal);
	PossibleSelections.Push(Low);
	
}

void ULimenDynamicAudioRangeCompressionSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	
	IFMODStudioModule* Module = FModuleManager::GetModulePtr<IFMODStudioModule>(TEXT("FMODStudio"));
	if (!Module || !Module->GetStudioSystem(EFMODSystemContext::Runtime)) { return; }
	const FName CurrentId = GetCurrentValue().Id;
	const float ParameterValue = CurrentId == LowOptionDisplayId ? 1.0f
		: CurrentId == NormalOptionDisplayId ? 0.0f
		: FCString::Atof(*CurrentId.ToString());
	UFMODBlueprintStatics::SetGlobalParameterByName(FMODParameter, ParameterValue);
}

#undef LOCTEXT_NAMESPACE
