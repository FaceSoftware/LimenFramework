// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenSetting.h"

#include "LogMacros/LimenLogMacros.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"


/** Initializes base metadata and saved-data lifecycle state. */
ULimenSetting::ULimenSetting()
{
	DevelopmentName = TEXT("DefaultSettingDevelopmentName");
	Category = FText::FromString(TEXT("DefaultCategory"));
	DisplayName = FText::FromString(TEXT("DefaultSettingDisplayName"));
	Description = FText::FromString(TEXT("Override this in a child class of ULimenSetting"));
	bHasInitialized = false;
	bShouldLoadData = false;
}

/** Associates the owner and applies the setting's initial default exactly once. */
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

/** Provides a post-initialization hook for settings with cross-setting dependencies. */
void ULimenSetting::NotifySubsystemInitialized(ULimenModularSettingsSubsystem* ModularSettingsSubsystem)
{
}

/** Returns the localized description configured for this setting. */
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

/** Allows editing by default; derived settings may impose restrictions. */
bool ULimenSetting::CanEdit() const
{
	return true;
}

/** Indicates that base settings do not reapply when the controller changes. */
bool ULimenSetting::ShouldReApplyOnPlayerControllerChange() const
{
	return false;
}

/** Indicates that base settings do not reapply when the pawn changes. */
bool ULimenSetting::ShouldReApplyOnPawnChange() const
{
	return false;
}

/** Applies the current value, updates applied state, and broadcasts completion. */
void ULimenSetting::ApplySetting(const bool bUserRequest)
{
	ApplySettingImplementation(bUserRequest);
	
	StoreAppliedValueFromCurrentValue();
	
	bIsApplied = true;
	OnSettingApplied.Broadcast(this);

	LIMEN_LOG(LogLimen, Log, this, TEXT("Applying setting %s"), *GetDevelopmentName().ToString());
}

/** Runs the apply implementation without touching applied state or broadcasting. */
void ULimenSetting::ReapplySetting()
{
	ApplySettingImplementation(false);

	LIMEN_LOG(LogLimen, Log, this, TEXT("Reapplying setting %s"), *GetDevelopmentName().ToString());
}

/** Returns whether the current value has been applied. */
bool ULimenSetting::IsApplied() const
{
	return bIsApplied;
}

/** Provides the optional base hook for initializing derived setting defaults. */
void ULimenSetting::SetDefaults()
{
}

/** Resets the current value and broadcasts that the setting changed. */
void ULimenSetting::SetDefaultValue()
{
	SetDefaultValueImplementation();
	bIsApplied = false;
	OnSettingUpdated.Broadcast(this);
}

/** Disables further saved-data loading after the load callback completes. */
void ULimenSetting::PostDataLoaded()
{
	bShouldLoadData = false;
}

/** Requires both storage-level eligibility and this setting's initialized state. */
bool ULimenSetting::ShouldLoadData() const
{
	if (!Super::ShouldLoadData())
	{
		return false;
	}

	return bShouldLoadData;
}
