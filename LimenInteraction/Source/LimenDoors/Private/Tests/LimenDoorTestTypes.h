// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Doors/LimenLockDoor.h"
#include "Keys/LimenKey.h"
#include "LimenDoorTestTypes.generated.h"

/** Test key exposing keyword assignment to automation tests. */
UCLASS(Transient)
class ALimenDoorTestKey : public ALimenKey
{
	GENERATED_BODY()

public:
	/** Assigns the keyword used by this test key. */
	void SetTestKeyword(FName Value) { Keyword = Value; }
};

/** Lock door exposing protected behavior and controlled key lookup for tests. */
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
	TObjectPtr<ALimenKey> TestKey; ///< Key returned by the test lookup override.
	mutable ULimenLock* LastLockContext = nullptr; ///< Most recent lock passed to key lookup.
	int32 UnlockAttempts = 0; ///< Number of unlock result callbacks observed.
	bool bLastUnlockSucceeded = false; ///< Success value from the most recent unlock callback.

protected:
	/** Captures the requested lock and returns the configured test key. */
	virtual ALimenKey* GetKeyFromPlayer(ULimenLock* LockContext, AController* InController, APawn* InPawn) const override
	{
		LastLockContext = LockContext;
		return TestKey.Get();
	}
	/** Records unlock callback results for assertions. */
	virtual void OnDoorTryUnlock(AController* InController, APawn* InPawn, bool bSuccess) override
	{
		++UnlockAttempts;
		bLastUnlockSucceeded = bSuccess;
	}
};