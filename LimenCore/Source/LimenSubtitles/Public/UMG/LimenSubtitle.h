// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Structs/SubtitleCoreStructs.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/LimenWidget.h"
#include "LimenSubtitle.generated.h"


class ULimenSubtitle;
DECLARE_MULTICAST_DELEGATE_OneParam(FSubtitleDelegate, ULimenSubtitle* /* SubtitlePtr */);

/** Widget that displays a timed sequence of subtitle cues. */
UCLASS(Abstract)
class LIMENSUBTITLES_API ULimenSubtitle : public ULimenWidget
{
	GENERATED_BODY()

public:
	/** Broadcast when the final cue has finished displaying. */
	FSubtitleDelegate OnSubtitleFinish;

	/** Creates a subtitle widget and initializes its display order. */
	explicit ULimenSubtitle(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	/** Hides the widget after native construction. */
	virtual void NativeConstruct() override;
	/** Clears active cue timers before destruction. */
	virtual void BeginDestroy() override;

	/** Sets the data table containing this subtitle sequence. */
	void SetSubtitleData(const UDataTable* InSubtitleData);
	/** Starts displaying cues in chronological table order. */
	void StartDisplayingSubtitles();
	/** Cancels pending cue timers. */
	void StopDisplayingSubtitles();

protected:
	/** Retains the table backing the cue rows. */
	TStrongObjectPtr<const UDataTable> SubtitleData;

	/** Notifies Blueprint when a cue becomes current. */
	UFUNCTION(BlueprintImplementableEvent)
	void SubtitleCueSet(const FLimenDialogueCue& InSubtitleCue);
	/** Applies the configured visible state to this widget. */
	virtual void ShowWidgetMethod() override;

private:
	/** Timer controlling the active cue's duration or start. */
	FTimerHandle CurrentCueTimerHandle;
	/** Timer reserved for scheduling the next cue. */
	FTimerHandle NextCueTimerHandle;
	/** Index of the cue currently being displayed. */
	int32 SubtitleIndex;

	/** Rows belonging to the configured subtitle data table. */
	TArray<FLimenDialogueCue*> SubtitleRows;
	/** Displays the currently indexed cue. */
	void ShowCurrentSubtitle();
	/** Hides the current cue and schedules the next one. */
	void HideCurrentSubtitle();
};
