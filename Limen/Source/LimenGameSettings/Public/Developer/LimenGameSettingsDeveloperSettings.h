// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Developer/LimenModularSettingsSubsystemDeveloperSettings.h"
#include "LimenGameSettingsDeveloperSettings.generated.h"

/** Developer configuration for the game settings subsystem. */
UCLASS(Config="Limen")
class LIMENGAMESETTINGS_API ULimenGameSettingsDeveloperSettings : public ULimenModularSettingsSubsystemDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Initializes the settings section name used by the modular settings subsystem. */
	ULimenGameSettingsDeveloperSettings()
	{
		SectionName = TEXT("Limen - Game Settings");
	}
};
