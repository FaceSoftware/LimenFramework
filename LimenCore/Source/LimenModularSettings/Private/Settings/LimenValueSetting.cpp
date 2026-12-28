// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenValueSetting.h"

#include "BlueprintLibraries/LimenCoreStatics.h"
#include "BlueprintLibraries/LimenMath.h"


/** @brief Initializes the numeric setting's default and current values. */
ULimenValueSetting::ULimenValueSetting() : DefaultSettingValue(0.f),
                                           DecimalsDisplayed(0),
                                           CurrentSettingValue(0.f),
                                           MinValuePerChange(1.f)
{
}

/** @brief Returns the minimum increment used when changing the value. */
float ULimenValueSetting::GetMinValuePerChange() const
{
	return MinValuePerChange;
}

/** @brief Returns the number of displayed decimal places. */
int32 ULimenValueSetting::GetDecimalCount() const
{
	return DecimalsDisplayed;
}

/** @brief Returns the configured numeric range. */
const TArray<float>& ULimenValueSetting::GetSettingValues() const &
{
	return ValueRange;
}

/** @brief Returns the current, potentially unapplied, numeric value. */
float ULimenValueSetting::GetCurrentValue() const
{
	return CurrentSettingValue;
}

/** @brief Returns the numeric value most recently applied. */
float ULimenValueSetting::GetAppliedValue() const
{
	return AppliedSettingValue;
}

/** @brief Checks that a value is finite and within the configured range. */
bool ULimenValueSetting::IsValueValid(const float& Test)
{
	return ValueRange.Num() == 2 && FMath::IsFinite(Test)
		&& FMath::IsFinite(ValueRange[0]) && FMath::IsFinite(ValueRange[1])
		&& Test >= ValueRange[0] && Test <= ValueRange[1];
}

/** @brief Validates and stores a new numeric value, notifying listeners on success. */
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

/** @brief Derives the default value increment from the displayed precision. */
void ULimenValueSetting::SetDefaults()
{
	// Super::SetDefaults();
	MinValuePerChange = FMath::Pow(10.f, -DecimalsDisplayed);
}

/** @brief Restores, validates and applies the persisted numeric value after loading. */
void ULimenValueSetting::PostDataLoaded()
{
	Super::PostDataLoaded();
	
	const float LoadedValue = FCString::Atof(*StringValue);
	if (UNLIKELY(!IsValueValid(LoadedValue)))
	{
		ULimenCoreStatics::LimenLog(
			this, FString::Printf(TEXT("Invalid saved value '%s' for '%s'"), *StringValue, *GetDisplayName().ToString()),
			ELogType::Error);
		
		SetDefaultValue();
	}
	else
	{
		// The saved value counts as applied even if the setting can't be edited right now.
		CurrentSettingValue = AppliedSettingValue = LoadedValue;
		MarkUnapplied();
		OnSettingUpdated.Broadcast(this);
	}
	
	if (CanEdit())
	{
		ApplySetting();
	}
}

/** @brief Reapplies the applied numeric value, restoring the pending value afterwards. */
void ULimenValueSetting::ReapplySetting()
{
	TGuardValue<float> CurrentValueGuard(CurrentSettingValue, AppliedSettingValue);
	Super::ReapplySetting();
}

/** @brief Persists the current value as the applied value. */
void ULimenValueSetting::StoreAppliedValueFromCurrentValue()
{
	// Super::StoreAppliedValueFromCurrentValue();
	AppliedSettingValue = CurrentSettingValue;
	StringValue = FString::SanitizeFloat(AppliedSettingValue);
}

/** @brief Sets the current and persisted values to the configured default. */
void ULimenValueSetting::SetDefaultValueImplementation()
{
	// Super::SetDefaultValueImplementation();
	CurrentSettingValue = DefaultSettingValue;
	StringValue = FString::SanitizeFloat(DefaultSettingValue);
}
