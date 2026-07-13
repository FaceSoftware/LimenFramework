// Copyright FaceSoftware. All rights reserved.


#include "Settings/LimenDynamicAudioRangeCompressionSetting.h"

#include "FMODBlueprintStatics.h"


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
	
	UFMODBlueprintStatics::SetGlobalParameterByName(FMODParameter, FCString::Atof(*GetCurrentValue().Id.ToString()));
}

#undef LOCTEXT_NAMESPACE
