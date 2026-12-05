// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenValueSetting.h"

#include "BlueprintLibraries/LimenCoreStatics.h"
#include "BlueprintLibraries/LimenMath.h"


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

const TArray<float>& ULimenValueSetting::GetSettingValues() const &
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
	return ValueRange.Num() == 2 && FMath::IsFinite(Test)
		&& FMath::IsFinite(ValueRange[0]) && FMath::IsFinite(ValueRange[1])
		&& Test >= ValueRange[0] && Test <= ValueRange[1];
}

bool ULimenValueSetting::SetNewValue(const float& NewValue)
{	
	if (!CanEdit() || !IsValueValid(NewValue))
	{
		ULimenCoreStatics::LimenLog(
			this, FString::Printf(TEXT("Error setting '%s' to '%f'"), *GetDisplayName().ToString(), NewValue),
			ELogType::Error);
		return false;
	}
 	
	CurrentSettingValue = NewValue;
	MarkUnapplied();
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

void ULimenValueSetting::StoreAppliedValueFromCurrentValue()
{
	// Super::StoreAppliedValueFromCurrentValue();
	AppliedSettingValue = CurrentSettingValue;
	StringValue = FString::SanitizeFloat(AppliedSettingValue);
}

void ULimenValueSetting::SetDefaultValueImplementation()
{
	// Super::SetDefaultValueImplementation();
	CurrentSettingValue = DefaultSettingValue;
	StringValue = FString::SanitizeFloat(DefaultSettingValue);
}
