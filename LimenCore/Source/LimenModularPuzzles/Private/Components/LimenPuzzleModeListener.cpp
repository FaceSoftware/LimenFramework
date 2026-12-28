// Copyright FaceSoftware. All Rights Reserved.


#include "Components/LimenPuzzleModeListener.h"


/** @brief Initializes the listener as inactive without ticking. */
ULimenPuzzleModeListener::ULimenPuzzleModeListener()
{
	PrimaryComponentTick.bCanEverTick = false;
	bCurrentPuzzleMode = false;
}

/** @brief Updates the current puzzle mode and broadcasts a change when the actor differs. */
void ULimenPuzzleModeListener::SetPuzzleMode(const bool bPuzzleMode, AActor* PuzzleActor)
{
	if (CurrentPuzzleActor == PuzzleActor) return;

#if WITH_EDITOR
	if (bPuzzleMode)
	{
		check(PuzzleActor != nullptr);
	}
#endif WITH_EDITOR

	CurrentPuzzleActor.Reset();
	bCurrentPuzzleMode = bPuzzleMode;
	CurrentPuzzleActor = bPuzzleMode ? PuzzleActor : nullptr;
	OnPuzzleModeChanged.Broadcast(bPuzzleMode, PuzzleActor);
}

/** @brief Returns the currently stored puzzle-mode state. */
bool ULimenPuzzleModeListener::IsPuzzleModeActive() const
{
	return bCurrentPuzzleMode;
}
