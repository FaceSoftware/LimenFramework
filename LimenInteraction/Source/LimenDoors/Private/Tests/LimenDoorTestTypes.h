// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Doors/LimenLockDoor.h"
#include "Keys/LimenKey.h"
#include "LimenDoorTestTypes.generated.h"

UCLASS(Transient)
class ALimenDoorTestKey : public ALimenKey
{
	GENERATED_BODY()

public:
	void SetTestKeyword(FName Value) { Keyword = Value; }
};

UCLASS(Transient)
class ALimenDoorTestActor : public ALimenLockDoor
{
	GENERATED_BODY()

public:
	using ALimenDoorBase::NotifyAnimationFinished;
	using ALimenDoorBase::ToggleOpenState;
	using ALimenLockDoor::InteractInsideHandle;
	using ALimenLockDoor::InteractOutsideHandle;

	UPROPERTY()
	TObjectPtr<ALimenKey> TestKey;
	mutable ULimenLock* LastLockContext = nullptr;
	int32 UnlockAttempts = 0;
	bool bLastUnlockSucceeded = false;

protected:
	virtual ALimenKey* GetKeyFromPlayer(ULimenLock* LockContext, AController* InController, APawn* InPawn) const override
	{
		LastLockContext = LockContext;
		return TestKey.Get();
	}
	virtual void OnDoorTryUnlock(AController* InController, APawn* InPawn, bool bSuccess) override
	{
		++UnlockAttempts;
		bLastUnlockSucceeded = bSuccess;
	}
};