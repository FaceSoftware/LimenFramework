// Copyright Face Software. All Rights Reserved.

#pragma once

#include "GameState/LimenGameStateBase.h"
#include "PlayerController/LimenPlayerControllerBase.h"
#include "LimenGameFrameworkTestTypes.generated.h"

/** Game-state test double that counts player-list change notifications. */
UCLASS()
class ALimenTestRegistryGameState : public ALimenGameStateBase
{
	GENERATED_BODY()

public:
	/** Number of player-list change notifications observed. */
	int32 Changes = 0;

protected:
	/** Forwards the change notification and increments the test counter. */
	virtual void PlayersListChanged() override
	{
		Super::PlayersListChanged();
		++Changes;
	}
};

/** Player-controller test double that tracks pawn delegate binding lifecycle. */
UCLASS()
class ALimenTestPossessionController : public ALimenPlayerControllerBase
{
	GENERATED_BODY()

public:
	/** Number of pawn delegate binding calls observed. */
	int32 Binds = 0;
	/** Number of pawn delegate unbinding calls observed. */
	int32 Unbinds = 0;
	/** Pawn currently recorded as bound by the test double. */
	TWeakObjectPtr<APawn> BoundPawn;

protected:
	/** Tracks a pawn binding after forwarding to the base implementation. */
	virtual void BindPawnDelegates(APawn* NewPawn) override
	{
		Super::BindPawnDelegates(NewPawn);
		++Binds;
		BoundPawn = NewPawn;
	}

	/** Tracks a pawn unbinding after forwarding to the base implementation. */
	virtual void UnbindPawnDelegates(APawn* PreviousPawn) override
	{
		Super::UnbindPawnDelegates(PreviousPawn);
		++Unbinds;
		BoundPawn.Reset();
	}
};