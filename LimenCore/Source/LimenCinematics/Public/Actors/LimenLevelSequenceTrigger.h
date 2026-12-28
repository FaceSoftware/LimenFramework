// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MovieSceneSequencePlaybackSettings.h"
#include "Actors/LimenGameplayActor.h"
#include "Interfaces/LimenSaveObjectInterface.h"
#include "LevelSequencePlayer.h"
#include "LimenLevelSequenceTrigger.generated.h"


class ALevelSequenceActor;
class ULevelSequence;
class UBoxComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLimenLevelSequenceTriggered, AActor*, TriggeringActor);

/** Actor that plays a level sequence when an eligible actor enters its trigger. */
UCLASS(Blueprintable)
class LIMENCINEMATICS_API ALimenLevelSequenceTrigger : public ALimenGameplayActor, public ILimenSaveObjectInterface
{
	GENERATED_BODY()

public:
	/** Broadcast when an actor activates this sequence trigger. */
	UPROPERTY(BlueprintAssignable)
	FLimenLevelSequenceTriggered OnTriggered;

	/** Creates the trigger and its collision component. */
	ALimenLevelSequenceTrigger();
	/** Initializes the trigger when play begins. */
	virtual void BeginPlay() override;
	/** Releases sequence resources when play ends. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Enables or disables collision-based triggering. */
	UFUNCTION(BlueprintCallable)
	void SetTriggerEnabled(const bool bNewEnabled);
	/** Returns whether this trigger is enabled. */
	UFUNCTION(BlueprintCallable)
	bool IsEnabled() const;

	/** Returns whether this trigger contributes data to a save. */
	virtual bool ShouldSaveData() const override;
	/** Returns whether this trigger restores data from a save. */
	virtual bool ShouldLoadData() const override;
	/** Prepares this trigger's state before saving. */
	virtual void PreDataSaved() override;
	/** Completes this trigger's save operation. */
	virtual void PostDataSaved() override;
	/** Prepares this trigger before loading saved state. */
	virtual void PreDataLoaded() override;
	/** Completes restoration of this trigger's saved state. */
	virtual void PostDataLoaded() override;
	/** Returns the deterministic identifier used to persist this trigger. */
	virtual FName GetUniqueDeterministicId() const override;

protected:
	/** Collision mode applied while the trigger is enabled. */
	inline static ECollisionEnabled::Type CollisionEnabledType = ECollisionEnabled::QueryAndPhysics;
	/** Collision mode applied while the trigger is disabled. */
	inline static ECollisionEnabled::Type CollisionDisabledType = ECollisionEnabled::NoCollision;

	/** Collision volume used to detect eligible actors. */
	UPROPERTY(EditAnywhere)
	TObjectPtr<UBoxComponent> TriggerBox;

	/** Stable identifier used when saving this trigger's state. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger")
	FName UniqueId;
	/** Actor classes permitted to activate this trigger. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger")
	TArray<TSubclassOf<AActor>> ActorsAllowedToTrigger;
	/** Level sequence played by this trigger. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger")
	TObjectPtr<ULevelSequence> LevelSequenceToPlay;
	/** Playback options for the configured level sequence. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger")
	FMovieSceneSequencePlaybackSettings SequencePlaybackSettings;
	/** Whether to release the sequence actor and player after playback finishes. The trigger itself is not destroyed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger")
	bool bDestroyAfterFinish;
	/** Whether this trigger may play its sequence more than once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger", meta=(EditCondition="!bDestroyAfterFinish"))
	bool bAllowMultipleExecution;
	/** Whether to load the sequence when the level starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger")
	bool bLoadSequenceOnLevelStart;
	/** Whether the trigger starts enabled. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Level Sequence Trigger")
	bool bStartEnabled;

	/** Handles entry into the trigger volume and starts eligible sequences. */
	UFUNCTION()
	virtual void TriggerBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
										UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
										const FHitResult& SweepResult);

	/** Responds to a change in the trigger's enabled state. */
	virtual void TriggerEnabledStateChanged(const bool bEnabled);
	/** Handles completion of the active sequence. */
	virtual void SequenceFinished();

private:
	/** Whether this trigger had already fired when its state was last saved. */
	UPROPERTY(SaveGame)
	bool bWasTriggered;
	/** Whether the trigger currently accepts overlap events. */
	bool bIsTriggerEnabled;
	/** Strong reference keeping the active sequence player alive. */
	TStrongObjectPtr<ULevelSequencePlayer> SequencePlayerStrongPtr;
	/** Non-owning reference to the actor playing the sequence. */
	TWeakObjectPtr<ALevelSequenceActor> SequenceActorWeakPtr;

	/** Loads the configured sequence and creates its player. */
	void LoadSequence();
	/** Releases the loaded sequence player and actor references. */
	void UnloadSequence();
	/** Starts playback of the loaded sequence. */
	void PlaySequence();
	/** Returns whether a valid sequence player has been created. */
	bool IsSequenceLoaded() const;
};
