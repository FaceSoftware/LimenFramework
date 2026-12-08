// Copyright Face Software. All Rights Reserved.


#include "Components/LimenLock.h"

#include "Keys/LimenKey.h"


/** Constructs an active lock with its default unlocked state. */
ULimenLock::ULimenLock(const FObjectInitializer& ObjectInitializer)
{
	bAutoActivate = true;
	bStartLocked = false;
	bIsLocked = bStartLocked;
}

/** Applies the configured start state, respecting component activation. */
void ULimenLock::BeginPlay()
{
	Super::BeginPlay();
	
	bIsLocked = bStartLocked && IsActive();
}

/** Stores the lock state to apply during BeginPlay. */
void ULimenLock::SetStartLocked(const bool bNewLocked)
{
	bStartLocked = bNewLocked;
}

/** Replaces the keyword accepted by this lock. */
void ULimenLock::SetKeyword(const FName& NewKeyword)
{
	Keyword = NewKeyword;
}

/** Returns the keyword required to operate this lock. */
FName ULimenLock::GetKeyword() const
{
	return Keyword;
}

/** Returns the effective state, treating inactive locks as unlocked. */
bool ULimenLock::IsLocked() const
{
	if (!IsActive())
	{
		return false;
	}
	return bIsLocked;
}

/** Assigns the stored state without broadcasting an event. */
void ULimenLock::SetLockedState(const bool bLocked)
{
	bIsLocked = bLocked;
}

/** Checks activity and keyword before changing state and broadcasting its transition event. */
bool ULimenLock::ChangeLockedState(AController* Controller, APawn* Pawn, FName Test, const bool bLock)
{	
	if (bLock == bIsLocked)
	{
		return true;
	}

	if (!IsActive())
	{
		return false;
	}
	
	if (!TryKeyword(Test)) return false;
	
	bIsLocked = bLock;
	bIsLocked ? OnLocked.Broadcast(Controller, Pawn)
			  : OnUnlocked.Broadcast(Controller, Pawn);

	return true;
}

/** Tries candidate keywords in order and changes state on the first accepted candidate. */
bool ULimenLock::ChangeLockedState(AController* Controller, APawn* Pawn, const TArray<const FName>& Keywords,
								   const bool bLock)
{
	for (const FName& Test : Keywords)
	{
		if (!ChangeLockedState(Controller, Pawn, Test, bLock)) continue;
		return true;
	}

	return false;
}

/** Checks whether the supplied keyword matches this lock. */
bool ULimenLock::TryKeyword(const FName& Test) const
{	
	return Test == Keyword;
}
