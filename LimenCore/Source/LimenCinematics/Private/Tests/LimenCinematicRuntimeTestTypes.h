// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Actors/LimenCinematicActor.h"
#include "Actors/LimenLevelSequenceTrigger.h"
#include "Components/LimenDynamicLevelSequenceComponent.h"
#include "GameFramework/Pawn.h"
#include "LimenCinematicRuntimeTestTypes.generated.h"

/** Pawn fixture that counts input enable/disable calls. */
UCLASS()
class ALimenCinematicRuntimePawn : public APawn
{
	GENERATED_BODY()
public:
	/** Number of calls to EnableInput. */
	int32 Enables = 0;
	/** Number of calls to DisableInput. */
	int32 Disables = 0;
	/** Counts input enabling before forwarding to the base implementation. */
	virtual void EnableInput(APlayerController* PlayerController) override { Super::EnableInput(PlayerController); ++Enables; }
	/** Counts input disabling before forwarding to the base implementation. */
	virtual void DisableInput(APlayerController* PlayerController) override { Super::DisableInput(PlayerController); ++Disables; }
};

/** Cinematic actor fixture exposing transition setup and start counts. */
UCLASS()
class ALimenCinematicRuntimeActor : public ALimenCinematicActor
{
	GENERATED_BODY()
public:
	/** Number of times the view target has been switched to this actor. */
	int32 Starts = 0;
	/** Configures the in- and out-transition blend durations. */
	void SetDelays(float In, float Out) { ViewTargetInTransitionParams.BlendTime = In; ViewTargetOutTransitionParams.BlendTime = Out; }
protected:
	/** Counts view-target activation before invoking the base behavior. */
	virtual void OnViewTargetSetToSelf() override { ++Starts; Super::OnViewTargetSetToSelf(); }
};

/** Sequence-trigger fixture with helpers for configuring and completing playback. */
UCLASS()
class ALimenSequenceRuntimeTrigger : public ALimenLevelSequenceTrigger
{
	GENERATED_BODY()
public:
	/** Number of recorded trigger callbacks. */
	int32 Triggers = 0;
	/** Sets the sequence and level-start loading, which is disabled unless requested. */
	void Configure(ULevelSequence* Sequence, bool bLoadOnStart = false) { LevelSequenceToPlay = Sequence; bLoadSequenceOnLevelStart = bLoadOnStart; }
	/** Returns the trigger's overlap box. */
	UBoxComponent* GetBox() const { return TriggerBox; }
	/** Invokes the sequence-finished path. */
	void Finish() { SequenceFinished(); }
	/** Counts a trigger notification. */
	UFUNCTION()
	void RecordTrigger(AActor* Actor) { ++Triggers; }
};

/** Dynamic sequence component fixture that counts playback starts. */
UCLASS()
class ULimenSequenceRuntimeComponent : public ULimenDynamicLevelSequenceComponent
{
	GENERATED_BODY()
public:
	/** Number of times sequence playback has started. */
	int32 Starts = 0;
	/** Sets the sequence asset used by the component. */
	void SetAsset(TSoftObjectPtr<ULevelSequence> Asset) { LevelSequenceAsset = Asset; }
	/** Counts playback starts before invoking the base implementation. */
	virtual void SequencePlay() override { ++Starts; Super::SequencePlay(); }
};