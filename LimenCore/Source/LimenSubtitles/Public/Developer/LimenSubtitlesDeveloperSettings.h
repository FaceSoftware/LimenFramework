// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Templates/SubclassOf.h"
#include "UMG/LimenSubtitle.h"
#include "UMG/LimenSubtitleDisplay.h"
#include "LimenSubtitlesDeveloperSettings.generated.h"

class UDialoguePlayerBase;
class ULimenSubtitleDisplay;
class ULimenSubtitle;
/** Project settings for subtitle timing and widget/player classes. */
UCLASS(Config=Limen)
class LIMENSUBTITLES_API ULimenSubtitlesDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Delay before subtitle display begins, in seconds. */
	UPROPERTY(EditAnywhere, Config, meta=(ClampMin="0"))
	float SubtitlesDelay;
	/** Delay before dialogue playback begins, in seconds. */
	UPROPERTY(EditAnywhere, Config, meta=(ClampMin="0"))
	float DialogueDelay;
	/** Widget class used to display subtitles. */
	UPROPERTY(EditAnywhere, Config)
	TSubclassOf<ULimenSubtitleDisplay> SubtitleDisplayWidgetClass;
	/** Widget class instantiated for each subtitle sequence. */
	UPROPERTY(EditAnywhere, Config)
	TSubclassOf<ULimenSubtitle> SubtitleWidgetClass;
	/** Dialogue player class used to play dialogue tables. */
	UPROPERTY(EditAnywhere, Config)
	TSubclassOf<UDialoguePlayerBase> DialoguePlayerClass;
	
	/** Initializes subtitle settings and their editor category. */
	ULimenSubtitlesDeveloperSettings(): SubtitlesDelay(0), DialogueDelay(0)
	{
		CategoryName = TEXT("Game");
		SectionName = TEXT("Limen Subtitles");
	}

	/** Returns the settings container name. */
	virtual FName GetContainerName() const override
	{
		return TEXT("Project");
	}

#if WITH_EDITOR

	/** Returns the localized settings section title. */
	virtual FText GetSectionText() const override
	{
		return FText::FromName(SectionName);
	}
	
#endif
};
