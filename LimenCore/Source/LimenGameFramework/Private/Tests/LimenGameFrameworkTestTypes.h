// Copyright Face Software. All Rights Reserved.

#pragma once

#include "GameState/LimenGameStateBase.h"
#include "PlayerController/LimenPlayerControllerBase.h"
#include "LimenGameFrameworkTestTypes.generated.h"

UCLASS()
class ALimenTestRegistryGameState : public ALimenGameStateBase
{
	GENERATED_BODY()

public:
	int32 Changes = 0;

protected:
	virtual void PlayersListChanged() override
	{
		Super::PlayersListChanged();
		++Changes;
	}
};

UCLASS()
class ALimenTestPossessionController : public ALimenPlayerControllerBase
{
	GENERATED_BODY()

public:
	int32 Binds = 0;
	int32 Unbinds = 0;
	TWeakObjectPtr<APawn> BoundPawn;

protected:
	virtual void BindPawnDelegates(APawn* NewPawn) override
	{
		Super::BindPawnDelegates(NewPawn);
		++Binds;
		BoundPawn = NewPawn;
	}

	virtual void UnbindPawnDelegates(APawn* PreviousPawn) override
	{
		Super::UnbindPawnDelegates(PreviousPawn);
		++Unbinds;
		BoundPawn.Reset();
	}
};