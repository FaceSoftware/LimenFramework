// Copyright FaceSoftware. All rights reserved.


#include "Settings/LimenCultureSetting.h"

#include "Internationalization/Culture.h"
#include "Kismet/KismetInternationalizationLibrary.h"


#define LOCTEXT_NAMESPACE "LocalizationSetting"


/** Sets the setting's user-facing name and description. */
ULimenCultureSetting::ULimenCultureSetting()
{
	DevelopmentName = TEXT("setting_culture");
	Category = LOCTEXT("Category", "Language");
	DisplayName = LOCTEXT("DisplayName", "Display Language");
	Description = LOCTEXT("Description", "The language to display.");
}

/** Builds the available culture choices and defaults to the current culture. */
void ULimenCultureSetting::SetDefaults()
{
	Super::SetDefaults();
	PossibleSelections.Empty();
	
	const TArray<FString> AvailableCultures = FTextLocalizationManager::Get().GetLocalizedCultureNames(
		ELocalizationLoadFlags::Game);
	
	for (const FString& CultureString : AvailableCultures)
	{
		const FCulturePtr CulturePtr = FInternationalization::Get().GetCulture(CultureString);
		if (CulturePtr.IsValid())
		{
			FSelectionSettingEntry Entry;
			Entry.Id = FName(CulturePtr->GetName()); // Fast lookup when applying setting
			Entry.SettingEntryDisplayText = FText::FromString(CulturePtr->GetNativeName());
			
			PossibleSelections.Add(Entry);
		}
	}
	
	const FCultureRef CultureRef = FInternationalization::Get().GetCurrentCulture();
	
	FSelectionSettingEntry DefaultEntry;
	DefaultEntry.Id = FName(CultureRef->GetName()); // Fast lookup when applying setting
	DefaultEntry.SettingEntryDisplayText = FText::FromString(CultureRef->GetNativeName());
	
	if (!PossibleSelections.ContainsByPredicate([&DefaultEntry](const FSelectionSettingEntry& Entry)
	{
		return Entry.Id == DefaultEntry.Id;
	}))
	{
		PossibleSelections.Add(DefaultEntry);
	}
	DefaultSelectionId = FName(DefaultEntry.Id);
}

/** Sets the current culture to the selected culture when it resolves successfully. */
void ULimenCultureSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	
	const TArray<FString> AvailableCultures = FTextLocalizationManager::Get().GetLocalizedCultureNames(
		ELocalizationLoadFlags::Game);
	
	const FString NewCultureName = GetCurrentValue().Id.ToString();
	
	const FCulturePtr NewCulturePtr = FInternationalization::Get().GetCulture(NewCultureName);
	check(NewCulturePtr.IsValid())
	
	if (UNLIKELY(!NewCulturePtr.IsValid())) { return; }
	
	FInternationalization::Get().SetCurrentCulture(NewCultureName);
}


#undef LOCTEXT_NAMESPACE
