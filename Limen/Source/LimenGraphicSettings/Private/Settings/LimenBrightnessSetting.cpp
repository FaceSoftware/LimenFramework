// Copyright © 2024 FaceSoftware. All rights reserved.


#include "Settings/LimenBrightnessSetting.h"

#include "TimerManager.h"
#include "BlueprintLibraries/LimenCoreStatics.h"
#include "Subsystems/LimenGraphicalSettingsSubsystem.h"


ULimenBrightnessSetting::ULimenBrightnessSetting()
{
	DevelopmentName = TEXT("setting_brightness");

	const FString CategoryStr = TEXT("Display");
	const FString DisplayNameStr = TEXT("Brightness");
	const FString DescriptionStr = TEXT("Adjust display brightness");

	Category = FText::FromString(CategoryStr);
	DisplayName = FText::FromString(DisplayNameStr);
	Description = FText::FromString(DescriptionStr);
}

void ULimenBrightnessSetting::SetDefaults()
{
	Super::SetDefaults();
	
	if (auto* Subsystem = GetOwnerSubsystem<ULimenGraphicalSettingsSubsystem>())
	{
		Subsystem->OnPostProcessSettingEvaluate.AddUObject(this, &ThisClass::PostProcessSettingEvaluate);
	}
}

bool ULimenBrightnessSetting::SetNewValue(const FUserBrightnessData& NewValue)
{
	if (!CanEdit() || !IsValueValid(NewValue))
	{
		ULimenCoreStatics::LimenLog(this, FString::Printf(TEXT("Error setting '%s' value"), *GetDisplayName().ToString()), ELogType::Error);
		return false;
	}	

	CurrentValue = NewValue;
	OnSettingUpdated.Broadcast(this);
	return true;
}

bool ULimenBrightnessSetting::IsValueValid(const FUserBrightnessData& Test)
{
	return FMath::IsFinite(Test.HighToneValue) && FMath::IsFinite(Test.LowToneValue)
		&& Test.HighToneValue >= DefaultValue.HighToneLimits.X && Test.HighToneValue <= DefaultValue.HighToneLimits.Y
		&& Test.LowToneValue >= DefaultValue.LowToneLimits.X && Test.LowToneValue <= DefaultValue.LowToneLimits.Y;
}

const TArray<FUserBrightnessData>& ULimenBrightnessSetting::GetSettingValues() const &
{
	static const TArray<FUserBrightnessData> DummyData;
	return DummyData;
}

FUserBrightnessData ULimenBrightnessSetting::GetCurrentValue() const
{
	return CurrentValue;
}

FUserBrightnessData ULimenBrightnessSetting::GetAppliedValue() const
{
	return AppliedValue;
}

void ULimenBrightnessSetting::PostDataLoaded()
{
	CurrentValue = AppliedValue;
	
	Super::PostDataLoaded();
}

void ULimenBrightnessSetting::StoreAppliedValueFromCurrentValue()
{
	// Super::StoreAppliedValueFromCurrentValue();
	
	AppliedValue = CurrentValue;
}

void ULimenBrightnessSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
}

void ULimenBrightnessSetting::SetDefaultValueImplementation()
{
	// Super::SetDefaultValueImplementation();
	CurrentValue = DefaultValue;
}

void ULimenBrightnessSetting::PostProcessSettingEvaluate(FPostProcessSettings& Settings) const
{
	Settings.bOverride_ColorGainHighlights = true;
	Settings.ColorGainHighlights.W = AppliedValue.HighToneValue;
	Settings.bOverride_ColorGainShadows = true;
	Settings.ColorGainShadows.W = AppliedValue.LowToneValue;
}
