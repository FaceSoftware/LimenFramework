// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Actors/LimenCinematicActor.h"
#include "Actors/LimenLevelSequenceTrigger.h"
#include "Components/LimenDynamicLevelSequenceComponent.h"
#include "GameFramework/Pawn.h"
#include "LimenCinematicRuntimeTestTypes.generated.h"

UCLASS()
class ALimenCinematicRuntimePawn : public APawn
{
	GENERATED_BODY()
public:
	int32 Enables = 0;
	int32 Disables = 0;
	virtual void EnableInput(APlayerController* PlayerController) override { Super::EnableInput(PlayerController); ++Enables; }
	virtual void DisableInput(APlayerController* PlayerController) override { Super::DisableInput(PlayerController); ++Disables; }
};

UCLASS()
class ALimenCinematicRuntimeActor : public ALimenCinematicActor
{
	GENERATED_BODY()
public:
	int32 Starts = 0;
	void SetDelays(float In, float Out) { ViewTargetInTransitionParams.BlendTime = In; ViewTargetOutTransitionParams.BlendTime = Out; }
protected:
	virtual void OnViewTargetSetToSelf() override { ++Starts; Super::OnViewTargetSetToSelf(); }
};

UCLASS()
class ALimenSequenceRuntimeTrigger : public ALimenLevelSequenceTrigger
{
	GENERATED_BODY()
public:
	int32 Triggers = 0;
	void Configure(ULevelSequence* Sequence) { LevelSequenceToPlay = Sequence; bLoadSequenceOnLevelStart = false; }
	UBoxComponent* GetBox() const { return TriggerBox; }
	void Finish() { SequenceFinished(); }
	UFUNCTION()
	void RecordTrigger(AActor* Actor) { ++Triggers; }
};

UCLASS()
class ULimenSequenceRuntimeComponent : public ULimenDynamicLevelSequenceComponent
{
	GENERATED_BODY()
public:
	int32 Starts = 0;
	void SetAsset(TSoftObjectPtr<ULevelSequence> Asset) { LevelSequenceAsset = Asset; }
	virtual void SequencePlay() override { ++Starts; Super::SequencePlay(); }
};