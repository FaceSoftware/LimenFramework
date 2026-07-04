// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenValueSetting.h"

#include "BlueprintLibraries/LimenCoreStatics.h"


ULimenValueSetting::ULimenValueSetting() : DefaultSettingValue(0.f),
										   DecimalsDisplayed(0),
										   CurrentSettingValue(0.f),
										   MinValuePerChange(1.f)
{
}

float ULimenValueSetting::GetMinValuePerChange() const
{
	return MinValuePerChange;
}

int32 ULimenValueSetting::GetDecimalCount() const
{
	return DecimalsDisplayed;
}

const TArray<float>& ULimenValueSetting::GetSettingValues() const
{
	return ValueRange;
}

float ULimenValueSetting::GetCurrentValue() const
{
	return CurrentSettingValue;
}

float ULimenValueSetting::GetAppliedValue() const
{
	return AppliedSettingValue;
}

bool ULimenValueSetting::IsValueValid(const float& Test)
{
	return Test >= ValueRange[0] && Test <= ValueRange[1];
}

bool ULimenValueSetting::SetNewValue(const float& NewValue)
{
	const float Multiplier = FMath::Pow(10.0f, DecimalsDisplayed);
	const float RelevantNumbers = FMath::FloorToFloat(NewValue * Multiplier);
	const float SanitizedSelection = RelevantNumbers / Multiplier;
	
	if (!CanEdit() || !IsValueValid(SanitizedSelection))
	{
		ULimenCoreStatics::LimenLog(this, FString::Printf(TEXT("Error setting '%s' to '%f'"), *GetDisplayName().ToString(), SanitizedSelection), ELogType::Error);
		return false;
	}
 	
	CurrentSettingValue = SanitizedSelection;
	OnSettingUpdated.Broadcast(this);
	return true;
}

void ULimenValueSetting::SetDefaults()
{
	// Super::SetDefaults();
	MinValuePerChange = FMath::Pow(10.f, -DecimalsDisplayed);
}

void ULimenValueSetting::PostDataLoaded()
{
	CurrentSettingValue = AppliedSettingValue = FCString::Atof(*StringValue);
	Super::PostDataLoaded();
}

void ULimenValueSetting::SetDefaultValueImplementation()
{
	// Super::SetDefaultValueImplementation();
	CurrentSettingValue = DefaultSettingValue;
	StringValue = FString::Printf(TEXT("%f"), DefaultSettingValue);
}

void ULimenValueSetting::ApplySettingImplementation(bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	AppliedSettingValue = GetCurrentValue();
	StringValue = FString::Printf(TEXT("%f"), AppliedSettingValue);
}
