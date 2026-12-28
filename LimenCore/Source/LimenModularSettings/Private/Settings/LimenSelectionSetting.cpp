// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenSelectionSetting.h"

#include "BlueprintLibraries/LimenCoreStatics.h"

#define LOCTEXT_NAMESPACE "Settings"


/** @brief Initializes the default selection identifier. */
ULimenSelectionSetting::ULimenSelectionSetting()
{	
	DefaultSelectionId = TEXT("DefaultSelection");
}

/** @brief Selects a value by its identifier. */
bool ULimenSelectionSetting::SetNewValue(const FName& ValueId)
{
	FSelectionSettingEntry Entry;
	Entry.Id = ValueId;
	return SetNewValue(Entry);
}

/** @brief Returns all available selection entries. */
const TArray<FSelectionSettingEntry>& ULimenSelectionSetting::GetSettingValues() const &
{
	return PossibleSelections;
}

/** @brief Returns the current, potentially unapplied, selection. */
FSelectionSettingEntry ULimenSelectionSetting::GetCurrentValue() const
{
	return FSelectionSettingEntry(CurrentSelection);
}

/** @brief Returns the selection most recently applied. */
FSelectionSettingEntry ULimenSelectionSetting::GetAppliedValue() const
{
	return FSelectionSettingEntry(AppliedSelection);
}

/** @brief Checks whether an entry is one of the configured selections. */
bool ULimenSelectionSetting::IsValueValid(const FSelectionSettingEntry& Test)
{
	return PossibleSelections.Contains(Test);
}

/** @brief Validates and stores a new selection, notifying listeners on success. */
bool ULimenSelectionSetting::SetNewValue(const FSelectionSettingEntry& NewValue)
{
	if (UNLIKELY(!CanEdit() || !IsValueValid(NewValue)))
	{
		ULimenCoreStatics::LimenLog(this, FString::Printf(TEXT("Error setting '%s' to '%s'"),
			*GetDisplayName().ToString(), *NewValue.DisplayTextToString()), ELogType::Error);
		return false;
	}
	
	CurrentSelection = NewValue.Id;
	MarkUnapplied();
	GetOnSettingUpdated().Broadcast(this);
	return true;
}

/** @brief Restores and applies the saved selection after data is loaded. */
void ULimenSelectionSetting::PostDataLoaded()
{
	Super::PostDataLoaded();
	
	const FSelectionSettingEntry* ValuePtr = PossibleSelections.FindByKey(AppliedSelection);
	if (UNLIKELY(!ValuePtr))
	{
		LimenLog(this, FString::Printf(TEXT("Unable to find value with id '%s'"),
			*AppliedSelection.ToString()), ELogType::Error);
		
		SetDefaultValue();
	}
	else
	{
		// Restoring a saved choice bypasses CanEdit(), otherwise it would be lost.
		CurrentSelection = ValuePtr->Id;
		MarkUnapplied();
		GetOnSettingUpdated().Broadcast(this);
	}
	
	if (CanEdit())
	{
		ApplySetting();
	}
}

/** @brief Reapplies the applied selection, restoring the pending selection afterwards. */
void ULimenSelectionSetting::ReapplySetting()
{
	// A saved id kept for a non-editable setting may not be a possible selection.
	TGuardValue<FName> CurrentSelectionGuard(CurrentSelection,
		PossibleSelections.FindByKey(AppliedSelection) ? AppliedSelection : DefaultSelectionId);
	Super::ReapplySetting();
}

/** @brief Copies the current selection into the applied-value state. */
void ULimenSelectionSetting::StoreAppliedValueFromCurrentValue()
{
	// Super::StoreAppliedValueFromCurrentValue();
	AppliedSelection = CurrentSelection;
}

/** @brief Sets the current selection identifier to its configured default. */
void ULimenSelectionSetting::SetDefaultValueImplementation()
{
	// Super::SetDefaultValueImplementation();
	CurrentSelection = DefaultSelectionId;
}

/** @brief Creates a toggle setting with enabled and disabled choices. */
ULimenToggleSetting::ULimenToggleSetting()
{
	EnabledEntry = FSelectionSettingEntry(LOCTEXT("ToggleSettingEnabled", "Enabled"), LOCTEXT("ToggleSettingEnabledDescription", "Enables this setting."));
	PossibleSelections.Push(EnabledEntry);
	
	DisabledEntry = FSelectionSettingEntry(LOCTEXT("ToggleSettingDisabled", "Disabled"), LOCTEXT("ToggleSettingDisabledDescription", "Disables this setting."));
	PossibleSelections.Push(DisabledEntry);
	
	DefaultSelectionId = EnabledEntry.Id;
}

/** @brief Returns whether the applied toggle value is enabled. */
bool ULimenToggleSetting::IsEnabled() const
{
	return GetAppliedValue() == EnabledEntry;
}

/** @brief Sets the pending toggle value. */
bool ULimenToggleSetting::SetNewToggleValue(const bool bNewValue)
{
	return SetNewValue(bNewValue ? EnabledEntry.Id : DisabledEntry.Id);
}

/** @brief Sets the enabled choice description from localized text. */
void ULimenToggleSetting::SetEnabledEntryDescription(const FText& InText)
{
	EnabledEntry.SettingEntryDescriptionText = InText;
	
	if (FSelectionSettingEntry* Entry = PossibleSelections.FindByKey(EnabledEntry.Id))
	{
		Entry->SettingEntryDescriptionText = InText;
		OnSettingPossibleValuesUpdated.Broadcast(this);
	}
}

/** @brief Sets the enabled choice description from a string. */
void ULimenToggleSetting::SetEnabledEntryDescription(const FString& InTextString)
{
	SetEnabledEntryDescription(FText::FromString(InTextString));
}

/** @brief Sets the disabled choice description from localized text. */
void ULimenToggleSetting::SetDisabledEntryDescription(const FText& InText)
{
	DisabledEntry.SettingEntryDescriptionText = InText;
	
	if (FSelectionSettingEntry* Entry = PossibleSelections.FindByKey(DisabledEntry.Id))
	{
		Entry->SettingEntryDescriptionText = InText;
		OnSettingPossibleValuesUpdated.Broadcast(this);
	}
}

/** @brief Sets the disabled choice description from a string. */
void ULimenToggleSetting::SetDisabledEntryDescription(const FString& InTextString)
{
	SetDisabledEntryDescription(FText::FromString(InTextString));
}

/** @brief Leaves the stored flag without external side effects. */
void ULimenToggleSetting::ApplySettingImplementation(const bool bUserRequest)
{
}


///
///
///



/** @brief Converts a boolean state to its corresponding selection entry. */
FSelectionSettingEntry ULimenToggleSetting::FormatSetting(const bool bEnabled) const
{
	check(PossibleSelections.Contains(EnabledEntry))
	check(PossibleSelections.Contains(DisabledEntry))
	return bEnabled ? EnabledEntry : DisabledEntry;
}

/** @brief Converts a selection entry to its boolean state. */
bool ULimenToggleSetting::UnFormatSetting(const FSelectionSettingEntry& Selection) const
{
	check(PossibleSelections.FindByKey(Selection.Id) != nullptr)
	return Selection == EnabledEntry;
}


#undef LOCTEXT_NAMESPACE
