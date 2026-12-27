// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LimenPuzzleModeListener.generated.h"


/** @brief Broadcast when puzzle mode changes, with the active state and associated puzzle actor. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPuzzleModeStateDelegate, const bool, bPuzzleModeActive, AActor*, PuzzleActor);

/** @brief Tracks puzzle mode and notifies listeners when it changes. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENMODULARPUZZLES_API ULimenPuzzleModeListener : public UActorComponent
{
	GENERATED_BODY()

public:
	/** @brief Broadcast when puzzle mode is entered or exited. */
	UPROPERTY(BlueprintAssignable)
	FPuzzleModeStateDelegate OnPuzzleModeChanged;

	/** @brief Creates the listener in the inactive state. */
	ULimenPuzzleModeListener();

	/** @brief Sets puzzle mode and associates the optional puzzle actor. */
	UFUNCTION(BlueprintCallable)
	void SetPuzzleMode(const bool bPuzzleMode, AActor* PuzzleActor = nullptr);
	/** @brief Returns whether puzzle mode is currently active. */
	UFUNCTION(BlueprintCallable)
	bool IsPuzzleModeActive() const;

protected:

private:
	/** @brief Current puzzle-mode state. */
	bool bCurrentPuzzleMode;
	/** @brief Actor associated with the current puzzle mode, if any. */
	TWeakObjectPtr<AActor> CurrentPuzzleActor;

	/** @brief Leaves puzzle mode when the current puzzle actor ends play. */
	UFUNCTION()
	void HandlePuzzleActorEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason);
};
