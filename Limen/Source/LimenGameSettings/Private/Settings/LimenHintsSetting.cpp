// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenHintsSetting.h"

#include "GameMode/LimenGameModeBase.h"
#include "GameplayManagers/LimenHintsManager.h"


ULimenHintsSetting::ULimenHintsSetting()
{
#define LOCTEXT_NAMESPACE "LimenHintsSetting"
	
	DevelopmentName = TEXT("setting_tutorialmsg");
	Category = LOCTEXT("Category", "General");
	DisplayName = LOCTEXT("DisplayName", "Tutorial Messages");
	Description = LOCTEXT("Description", "Whether to display tutorial (hint) messages.");
	EnabledEntry.SettingEntryDescriptionText = LOCTEXT("EnabledEntryDescription", "Enables hints.");
	DisabledEntry.SettingEntryDescriptionText = LOCTEXT("DisabledEntryDescription", "Disables hints.");
	
#undef LOCTEXT_NAMESPACE
	
	HintsManagerClass = ALimenHintsManager::StaticClass();
}

void ULimenHintsSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	
	check(HintsManagerClass != nullptr)

	const auto* GameMode = GetWorld()->GetAuthGameMode<ALimenGameModeBase>();
	if (!GameMode) { return; }
	
	auto* HintsManager = GameMode->GetManager<ALimenHintsManager>(HintsManagerClass);
	if (!HintsManager) { return; }
	
	UnFormatSetting(GetCurrentValue()) ? HintsManager->EnableHints() : HintsManager->DisableHints();
}
