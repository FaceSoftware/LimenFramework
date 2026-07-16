// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenSelectionSetting.h"

#include "BlueprintLibraries/LimenCoreStatics.h"

#define LOCTEXT_NAMESPACE "Settings"


ULimenSelectionSetting::ULimenSelectionSetting()
{	
	DefaultSelectionId = TEXT("DefaultSelection");
}

bool ULimenSelectionSetting::SetNewValue(const FName& ValueId)
{
	FSelectionSettingEntry Entry;
	Entry.Id = ValueId;
	return SetNewValue(Entry);
}

const TArray<FSelectionSettingEntry>& ULimenSelectionSetting::GetSettingValues() const &
{
	return PossibleSelections;
}

FSelectionSettingEntry ULimenSelectionSetting::GetCurrentValue() const
{
	return FSelectionSettingEntry(CurrentSelection);
}

FSelectionSettingEntry ULimenSelectionSetting::GetAppliedValue() const
{
	return FSelectionSettingEntry(AppliedSelection);
}

bool ULimenSelectionSetting::IsValueValid(const FSelectionSettingEntry& Test)
{
	return PossibleSelections.Contains(Test);
}

bool ULimenSelectionSetting::SetNewValue(const FSelectionSettingEntry& NewValue)
{
	if (UNLIKELY(!CanEdit() || !IsValueValid(NewValue)))
	{
		ULimenCoreStatics::LimenLog(this, FString::Printf(TEXT("Error setting '%s' to '%s'"),
			*GetDisplayName().ToString(), *NewValue.DisplayTextToString()), ELogType::Error);
		return false;
	}
	
	CurrentSelection = NewValue.Id;
	GetOnSettingUpdated().Broadcast(this);
	return true;
}

void ULimenSelectionSetting::PostDataLoaded()
{
	Super::PostDataLoaded();
	
	const FSelectionSettingEntry* ValuePtr = PossibleSelections.FindByKey(AppliedSelection);
	if (UNLIKELY(!ValuePtr))
	{
		LimenLog(this, FString::Printf(TEXT("Unable to find value with id '%s'"),
			*DefaultSelectionId.ToString()), ELogType::Error);
		
		SetDefaultValue();
	}
	else
	{
		SetNewValue(*ValuePtr);
	}
	ApplySetting();
}

void ULimenSelectionSetting::StoreAppliedValueFromCurrentValue()
{
	// Super::StoreAppliedValueFromCurrentValue();
	AppliedSelection = CurrentSelection;
}

void ULimenSelectionSetting::SetDefaultValueImplementation()
{
	// Super::SetDefaultValueImplementation();

	if (const FSelectionSettingEntry* DefaultValuePtr = PossibleSelections.FindByKey(DefaultSelectionId);
		UNLIKELY(!DefaultValuePtr))
	{
		LimenLog(this, FString::Printf(TEXT("Unable to find value with id '%s'"),
			*DefaultSelectionId.ToString()));
	}
	else
	{
		SetNewValue(*DefaultValuePtr);
	}
}

ULimenToggleSetting::ULimenToggleSetting()
{
	EnabledEntry = FSelectionSettingEntry(LOCTEXT("ToggleSettingEnabled", "Enabled"), LOCTEXT("ToggleSettingEnabledDescription", "Enables this setting."));
	PossibleSelections.Push(EnabledEntry);
	
	DisabledEntry = FSelectionSettingEntry(LOCTEXT("ToggleSettingDisabled", "Disabled"), LOCTEXT("ToggleSettingDisabledDescription", "Disables this setting."));
	PossibleSelections.Push(DisabledEntry);
	
	DefaultSelectionId = bEnabledByDefault ? EnabledEntry.Id : DisabledEntry.Id;
}

bool ULimenToggleSetting::IsEnabled() const
{
	return GetAppliedValue() == EnabledEntry;
}

bool ULimenToggleSetting::SetNewToggleValue(const bool bNewValue)
{
	return SetNewValue(bNewValue ? EnabledEntry.Id : DisabledEntry.Id);
}

void ULimenToggleSetting::SetEnabledEntryDescription(const FText& InText)
{
	EnabledEntry.SettingEntryDescriptionText = InText;
}

void ULimenToggleSetting::SetEnabledEntryDescription(const FString& InTextString)
{
	EnabledEntry.SettingEntryDescriptionText = FText::FromString(InTextString);
}

void ULimenToggleSetting::SetDisabledEntryDescription(const FText& InText)
{
	DisabledEntry.SettingEntryDescriptionText = InText;
}

void ULimenToggleSetting::SetDisabledEntryDescription(const FString& InTextString)
{
	DisabledEntry.SettingEntryDescriptionText = FText::FromString(InTextString);
}


///
///
///



FSelectionSettingEntry ULimenToggleSetting::FormatSetting(const bool bEnabled) const
{
	check(PossibleSelections.Contains(EnabledEntry))
	check(PossibleSelections.Contains(DisabledEntry))
	return bEnabled ? EnabledEntry : DisabledEntry;
}

bool ULimenToggleSetting::UnFormatSetting(const FSelectionSettingEntry& Selection) const
{
	check(PossibleSelections.FindByKey(Selection.Id) != nullptr)
	return Selection == EnabledEntry;
}


#undef LOCTEXT_NAMESPACE
