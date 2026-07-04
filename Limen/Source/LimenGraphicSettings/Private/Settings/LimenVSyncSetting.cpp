// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenVSyncSetting.h"

#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"


ULimenVSyncSetting::ULimenVSyncSetting()
{
	DevelopmentName = TEXT("setting_vsync");
	Category = FText::FromString(TEXT("Display"));
	DisplayName = FText::FromString(TEXT("VSync"));
	Description = FText::FromString(TEXT("Syncs the game's framerate with the screen's refresh rate to avoid tearing."));
}

void ULimenVSyncSetting::ApplySettingImplementation(bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	
	check(GEngine)
	check(GEngine->GetGameUserSettings())

	GEngine->GetGameUserSettings()->SetVSyncEnabled(UnFormatSetting(GetCurrentValue()));
	GEngine->GetGameUserSettings()->ApplySettings(true);
}
