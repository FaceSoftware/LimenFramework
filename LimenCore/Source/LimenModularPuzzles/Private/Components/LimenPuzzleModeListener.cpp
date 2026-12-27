// Copyright FaceSoftware. All Rights Reserved.


#include "Components/LimenPuzzleModeListener.h"
#include "GameFramework/Actor.h"


/** @brief Initializes the listener as inactive without ticking. */
ULimenPuzzleModeListener::ULimenPuzzleModeListener()
{
	PrimaryComponentTick.bCanEverTick = false;
	bCurrentPuzzleMode = false;
}

/** @brief Updates the current puzzle mode and broadcasts a change when the mode or actor differs. */
void ULimenPuzzleModeListener::SetPuzzleMode(const bool bPuzzleMode, AActor* PuzzleActor)
{
	if (bPuzzleMode && !IsValid(PuzzleActor))
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: SetPuzzleMode(true) requires a valid puzzle actor."), *GetPathName());
		return;
	}

	AActor* NewActor = bPuzzleMode ? PuzzleActor : nullptr;
	if (bCurrentPuzzleMode == bPuzzleMode && CurrentPuzzleActor.Get() == NewActor) return;

	if (AActor* OldActor = CurrentPuzzleActor.Get())
	{
		OldActor->OnEndPlay.RemoveDynamic(this, &ThisClass::HandlePuzzleActorEndPlay);
	}

	bCurrentPuzzleMode = bPuzzleMode;
	CurrentPuzzleActor = NewActor;
	if (NewActor)
	{
		NewActor->OnEndPlay.AddUniqueDynamic(this, &ThisClass::HandlePuzzleActorEndPlay);
	}
	OnPuzzleModeChanged.Broadcast(bPuzzleMode, PuzzleActor);
}

/** @brief Returns the currently stored puzzle-mode state. */
bool ULimenPuzzleModeListener::IsPuzzleModeActive() const
{
	return bCurrentPuzzleMode;
}

/** @brief Leaves puzzle mode when the current puzzle actor is destroyed or unloaded. */
void ULimenPuzzleModeListener::HandlePuzzleActorEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason)
{
	if (CurrentPuzzleActor.Get() == Actor)
	{
		SetPuzzleMode(false);
	}
}
