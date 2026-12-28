// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Developer/LimenModularSettingsSubsystemDeveloperSettings.h"
#include "LimenAudioDeveloperSettings.generated.h"

/** Developer configuration for the audio settings subsystem. */
UCLASS(Config="Limen")
class LIMENAUDIOSETTINGS_API ULimenAudioDeveloperSettings : public ULimenModularSettingsSubsystemDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Initializes the settings section displayed in project configuration. */
	ULimenAudioDeveloperSettings()
	{
		SectionName = TEXT("Limen - Audio Settings");
	}
};
