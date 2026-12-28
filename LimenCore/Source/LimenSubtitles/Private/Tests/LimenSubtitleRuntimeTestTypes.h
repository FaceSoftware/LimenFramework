// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DialoguePlayer/DialoguePlayerBase.h"
#include "LimenSubtitleRuntimeTestTypes.generated.h"

/** Runtime dialogue player used to observe playback lifecycle behavior in automation tests. */
UCLASS()
class ULimenSubtitleRuntimePlayer : public UDialoguePlayerBase
{
	GENERATED_BODY()
public:
	/** Number of times playback has started. */
	int32 Starts = 0;
	/** Number of times the finish event has been recorded. */
	int32 Finishes = 0;
	/** Whether playback should finish immediately after starting. */
	bool bFinishImmediately = false;
	/** Starts playback and optionally finishes it immediately. */
	virtual void PlayDialogue(const UDataTable* Data) override
	{
		Super::PlayDialogue(Data);
		++Starts;
		if (bFinishImmediately) { FinishPlayDialogue(); }
	}
	/** Records a playback-finished notification. */
	void RecordFinish(UDialoguePlayerBase* Player) { ++Finishes; }
};

/** Runtime player variant that completes each playback as soon as it starts. */
UCLASS()
class ULimenSubtitleImmediateRuntimePlayer : public ULimenSubtitleRuntimePlayer
{
	GENERATED_BODY()
public:
	/** Enables immediate completion before delegating to the base test player. */
	virtual void PlayDialogue(const UDataTable* Data) override
	{
		bFinishImmediately = true;
		Super::PlayDialogue(Data);
	}
};