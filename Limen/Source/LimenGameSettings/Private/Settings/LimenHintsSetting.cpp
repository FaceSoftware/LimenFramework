// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenHintsSetting.h"

#include "Engine/World.h"
#include "GameMode/LimenGameModeBase.h"
#include "GameplayManagers/LimenHintsManager.h"

#define LOCTEXT_NAMESPACE "LimenHintsSetting"


/** Configures the setting's display text and default hints manager class. */
ULimenHintsSetting::ULimenHintsSetting()
{
	
	DevelopmentName = TEXT("setting_tutorialmsg");
	Category = LOCTEXT("Category", "General");
	DisplayName = LOCTEXT("DisplayName", "Tutorial Messages");
	Description = LOCTEXT("Description", "Whether to display tutorial (hint) messages.");
	EnabledEntry.SettingEntryDescriptionText = LOCTEXT("EnabledEntryDescription", "Enables hints.");
	DisabledEntry.SettingEntryDescriptionText = LOCTEXT("DisabledEntryDescription", "Disables hints.");
	
	HintsManagerClass = ALimenHintsManager::StaticClass();
}

/** Applies the selected state to the active game's hints manager when available. */
void ULimenHintsSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	
	check(HintsManagerClass != nullptr)

	const UWorld* World = GetWorld();
	if (!World) { return; }
	
	const auto* GameMode = World->GetAuthGameMode<ALimenGameModeBase>();
	if (!GameMode) { return; }
	
	auto* HintsManager = GameMode->GetManager<ALimenHintsManager>(HintsManagerClass);
	if (!HintsManager) { return; }
	
	UnFormatSetting(GetCurrentValue()) ? HintsManager->EnableHints() : HintsManager->DisableHints();
}


#undef LOCTEXT_NAMESPACE
