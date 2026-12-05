// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DialoguePlayer/DialoguePlayerBase.h"
#include "LimenSubtitleRuntimeTestTypes.generated.h"

UCLASS()
class ULimenSubtitleRuntimePlayer : public UDialoguePlayerBase
{
	GENERATED_BODY()
public:
	int32 Starts = 0;
	int32 Finishes = 0;
	bool bFinishImmediately = false;
	virtual void PlayDialogue(const UDataTable* Data) override
	{
		Super::PlayDialogue(Data);
		++Starts;
		if (bFinishImmediately) { FinishPlayDialogue(); }
	}
	void RecordFinish(UDialoguePlayerBase* Player) { ++Finishes; }
};

UCLASS()
class ULimenSubtitleImmediateRuntimePlayer : public ULimenSubtitleRuntimePlayer
{
	GENERATED_BODY()
public:
	virtual void PlayDialogue(const UDataTable* Data) override
	{
		bFinishImmediately = true;
		Super::PlayDialogue(Data);
	}
};