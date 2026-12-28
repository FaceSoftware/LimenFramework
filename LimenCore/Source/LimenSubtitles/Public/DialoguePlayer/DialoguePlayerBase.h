// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "DialoguePlayerBase.generated.h"


class UDataTable;
class UDialoguePlayerBase;

DECLARE_MULTICAST_DELEGATE_OneParam(FDialogueEvent, UDialoguePlayerBase* /* DialoguePlayer */);

/** Base UObject interface for playing a dialogue data table. */
UCLASS(Abstract)
class LIMENSUBTITLES_API UDialoguePlayerBase : public UObject
{
	GENERATED_BODY()

public:
	/** Creates a player with a unique player identifier. */
	UDialoguePlayerBase();
	/** Checks that an active dialogue was explicitly completed. */
	virtual void BeginDestroy() override;

	/** Begins playback of the specified dialogue table. */
	virtual void PlayDialogue(const UDataTable* InDialogueData);
	/** Completes playback and notifies finish subscribers. */
	virtual void FinishPlayDialogue();
	/** Stops playback and completes the current session. */
	virtual void StopDialogue();

	/** Subscribes an object method to dialogue completion. */
	template<typename UserClass>
	FORCEINLINE void SubscribeToFinishEvent(UserClass* Object, typename TMemFunPtrType<false, UserClass, void(UDialoguePlayerBase*)>::Type InFunc)
	{
		OnDialogueFinished.AddUObject(Object, InFunc);
	}

	/** Returns the table associated with the current playback. */
	const UDataTable* GetDialogueData() const;
	/** Returns this player's stable session identifier. */
	FGuid GetPlayerId() const;

private:
	/** Dialogue data retained while the player is active. */
	TWeakObjectPtr<const UDataTable> DialogueData;
	/** Subscribers notified when playback completes. */
	FDialogueEvent OnDialogueFinished;
	/** Completion state for the current playback session. */
	TOptional<bool> bHasFinished;
	/** Unique identifier assigned to this player. */
	FGuid PlayerId;
};
