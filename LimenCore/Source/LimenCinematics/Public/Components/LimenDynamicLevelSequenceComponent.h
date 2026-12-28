// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "LevelSequence.h"
#include "MovieSceneSequencePlaybackSettings.h"
#include "Components/ActorComponent.h"
#include "UObject/StrongObjectPtr.h"
#include "LimenDynamicLevelSequenceComponent.generated.h"


class ULevelSequencePlayer;
class ALevelSequenceActor;

/** Actor component that loads and controls a level sequence dynamically. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENCINEMATICS_API ULimenDynamicLevelSequenceComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	/** Creates the dynamic sequence component. */
	ULimenDynamicLevelSequenceComponent();
	/** Releases sequence resources when the owning actor ends play. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	/** Activates sequence playback when component activation is requested. */
	virtual void Activate(bool bReset) override;
	/** Deactivates sequence playback. */
	virtual void Deactivate() override;
	/** Determines whether this component should activate. */
	virtual bool ShouldActivate() const override;

	/** Loads and plays the configured sequence. */
	UFUNCTION(BlueprintCallable)
	void PlaySequence();
	/** Stops sequence playback. */
	UFUNCTION(BlueprintCallable)
	void StopSequence();
	
	/** Returns whether the sequence is currently playing. */
	UFUNCTION(BlueprintCallable)
	bool IsPlaying() const;

	/** Returns the player for the loaded sequence, if available. */
	UFUNCTION(BlueprintCallable)
	ULevelSequencePlayer* GetSequencePlayer() const;

protected:
	/** Soft reference to the sequence loaded for playback. */
	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<ULevelSequence> LevelSequenceAsset;
	/** Playback options applied to the sequence. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Playback", meta=(ShowOnlyInnerProperties, ExposeOnSpawn))
	FMovieSceneSequencePlaybackSettings PlaybackSettings;

	/** Starts playback after the sequence has been loaded. */
	UFUNCTION()
	virtual void SequencePlay();
	/** Starts reverse playback after the sequence has been loaded. */
	UFUNCTION()
	virtual void SequencePlayReverse();
	/** Stops playback in response to a sequence event. */
	UFUNCTION()
	virtual void SequenceStop();
	/** Pauses playback in response to a sequence event. */
	UFUNCTION()
	virtual void SequencePause();
	/** Handles completion of sequence playback. */
	UFUNCTION()
	virtual void SequenceFinished();

private:
	/** Strong reference to the loaded sequence asset. */
	TStrongObjectPtr<ULevelSequence> LevelSequence;
	/** Sequence actor associated with the loaded player. */
	TWeakObjectPtr<ALevelSequenceActor> SequenceActor;
	/** Timer delaying playback until asynchronous setup completes. */
	FTimerHandle PendingPlayTimerHandle;
	/** Whether sequence playback is currently active. */
	bool bIsPlaying;

	/** Creates and configures the sequence player and actor. */
	void SetupComponent();
	/** Releases the sequence player and actor resources. */
	void UnSetupComponent();

	/** Performs playback once loading and setup are complete. */
	void PlaySequenceInternal();
};
