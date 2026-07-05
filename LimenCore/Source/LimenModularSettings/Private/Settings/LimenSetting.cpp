// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenSetting.h"

#include "LogMacros/LimenLogMacros.h"


ULimenSetting::ULimenSetting()
{
	DevelopmentName = TEXT("DefaultSettingDevelopmentName");
	Category = FText::FromString(TEXT("DefaultCategory"));
	DisplayName = FText::FromString(TEXT("DefaultSettingDisplayName"));
	Description = FText::FromString(TEXT("Override this in a child class of ULimenSetting"));
	bHasInitialized = false;
	bShouldLoadData = false;
}

void ULimenSetting::InitializeSetting(ULimenModularSettingsSubsystem* InOwnerSubsystem)
{
	if (bHasInitialized) { return; }

	check(InOwnerSubsystem != nullptr)
	OwnerSubsystem = InOwnerSubsystem;
	
	SetDefaults();
	SetDefaultValue();
	ApplySetting();
	bHasInitialized = true;
	bShouldLoadData = true;

	LIMEN_LOG(LogLimen, Log, this, TEXT("Initialized setting %s"), *GetDevelopmentName().ToString());
}

void ULimenSetting::NotifySubsystemInitialized(ULimenModularSettingsSubsystem* ModularSettingsSubsystem)
{
}

const FText& ULimenSetting::GetDescription() const
{
	return Description;
}

Limen::ModularSettings::FLimenSettingInterface::FSettingUpdated& ULimenSetting::GetOnSettingPossibleValuesUpdated() &
{
	return OnSettingPossibleValuesUpdated;
}

Limen::ModularSettings::FLimenSettingInterface::FSettingUpdated& ULimenSetting::GetOnSettingUpdated() &
{
	return OnSettingUpdated;
}

Limen::ModularSettings::FLimenSettingInterface::FSettingUpdated& ULimenSetting::GetOnSettingApplied() &
{
	return OnSettingApplied;
}

Limen::ModularSettings::FLimenSettingInterface::FSettingUpdated& ULimenSetting::GetOnSettingEditableStateChanged() &
{
	return OnSettingEditableStateChanged;
}

bool ULimenSetting::CanEdit() const
{
	return true;
}

bool ULimenSetting::ShouldReApplyOnPlayerControllerChange() const
{
	return false;
}

bool ULimenSetting::ShouldReApplyOnPawnChange() const
{
	return false;
}

void ULimenSetting::ApplySetting(const bool bUserRequest)
{
	ApplySettingImplementation(bUserRequest);
	
	StoreAppliedValueFromCurrentValue();
	
	bIsApplied = true;
	OnSettingApplied.Broadcast(this);

	LIMEN_LOG(LogLimen, Log, this, TEXT("Applying setting %s"), *GetDevelopmentName().ToString());
}

bool ULimenSetting::IsApplied() const
{
	return bIsApplied;
}

void ULimenSetting::SetDefaults()
{
}

void ULimenSetting::SetDefaultValue()
{
	SetDefaultValueImplementation();
	bIsApplied = false;
	OnSettingUpdated.Broadcast(this);
}


void ULimenSetting::PostDataLoaded()
{
	bShouldLoadData = false;
}

bool ULimenSetting::ShouldLoadData() const
{
	if (!Super::ShouldLoadData())
	{
		return false;
	}

	return bShouldLoadData;
}
