// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenWidget.h"
#include "LimenSubtitleDisplay.generated.h"


class ULimenSubtitle;

typedef TMap<ULimenSubtitle*, FTimerHandle> FSubtitleMap;
typedef TPair<ULimenSubtitle*, FTimerHandle> FSubtitlesPair;

/** Widget managing the active subtitle widgets shown on screen. */
UCLASS(Abstract)
class LIMENSUBTITLES_API ULimenSubtitleDisplay : public ULimenWidget
{
	GENERATED_BODY()

public:
	/** Removes active subtitle widgets before destruction. */
	virtual void BeginDestroy() override;
	/** Adds a subtitle widget to the display and starts its sequence. */
	void AddSubtitle(ULimenSubtitle* InSubtitle);
	/** Stops and removes a subtitle widget from the display. */
	void RemoveSubtitle(ULimenSubtitle* InSubtitle);

protected:
	/** Handles dismissal of an individual subtitle widget. */
	virtual void SubtitleDismissed(ULimenSubtitle* Subtitle);
	
	/** Adds a subtitle widget to the screen in Blueprint. */
	UFUNCTION(BlueprintImplementableEvent)
	void AddToScreen(ULimenSubtitle* NewSubtitle);
	
	/** Removes a subtitle widget from the screen in Blueprint. */
	UFUNCTION(BlueprintImplementableEvent)
	void RemoveFromScreen(ULimenSubtitle* NewSubtitle);	

	/** Returns active subtitle widgets in reverse insertion order. */
	UFUNCTION(BlueprintCallable)
	TArray<ULimenSubtitle*> GetSortedSubtitles() const;
	
private:
	/** Subtitle widgets currently managed by this display. */
	UPROPERTY()
	TArray<ULimenSubtitle*> ActiveSubtitles;
};
