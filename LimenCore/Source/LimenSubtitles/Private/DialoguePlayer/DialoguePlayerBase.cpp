// Copyright © 2024 FaceSoftware. All rights reserved.


#include "DialoguePlayer/DialoguePlayerBase.h"


UDialoguePlayerBase::UDialoguePlayerBase() : Super()
{
	PlayerId = FGuid::NewGuid();
}

void UDialoguePlayerBase::BeginDestroy()
{
	UObject::BeginDestroy();

	if (bHasFinished.IsSet())
	{
		ensureMsgf(bHasFinished.GetValue(), TEXT("Call UDialoguePlayerBase::FinishPlayDialogue so the subsystem knows when to cleanup dialogue players."));
	}
}

void UDialoguePlayerBase::PlayDialogue(const UDataTable* InDialogueData)
{
	bHasFinished = false;
	DialogueData = InDialogueData;
}

void UDialoguePlayerBase::FinishPlayDialogue()
{
	if (!bHasFinished.IsSet() || bHasFinished.GetValue()) return;
	bHasFinished = true;
	OnDialogueFinished.Broadcast(this);
}

void UDialoguePlayerBase::StopDialogue()
{
	FinishPlayDialogue();
}

const UDataTable* UDialoguePlayerBase::GetDialogueData() const
{
	return DialogueData.Get();
}

FGuid UDialoguePlayerBase::GetPlayerId() const
{
	return PlayerId;
}
