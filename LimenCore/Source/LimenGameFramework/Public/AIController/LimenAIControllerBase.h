// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeTypes.h"
#include "Perception/AIPerceptionComponent.h"
#include "LimenAIControllerBase.generated.h"


class UBehaviorTreeComponent;
class UBlackboardComponent;
struct FActorPerceptionUpdateInfo;
struct FAIStimulus;
class UAIPerceptionComponent;

/** Base AI controller that owns behavior-tree components and tracks recent perception stimuli. */
UCLASS()
class LIMENGAMEFRAMEWORK_API ALimenAIControllerBase : public AAIController
{
	GENERATED_BODY()

public:
	/** Identifier used to index stimuli reported by the perception system. */
	using FPerceptionInstigatorId = int32;
	
	/** Creates and initializes the controller's behavior, blackboard, and perception components. */
	explicit ALimenAIControllerBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	/** Binds perception update and forgotten events after components are initialized. */
	virtual void PostInitializeComponents() override;

	/** Resumes brain logic, if a brain component exists, with the supplied reason. */
	UFUNCTION(BlueprintCallable)
	void ResumeBrainLogic(const FString& Reason);
	/** Pauses brain logic, if a brain component exists, with the supplied reason. */
	UFUNCTION(BlueprintCallable)
	void PauseBrainLogic(const FString& Reason);
	
	/** Returns the most recently received successfully sensed stimulus, or null if none exists. */
	const FActorPerceptionUpdateInfo* GetMostRecentActiveStimulus() const;
	/** Returns the most recently received remembered stimulus, or null if none exists. */
	const FActorPerceptionUpdateInfo* GetMostRecentRememberedStimulus() const;
	
protected:
	UPROPERTY(EditDefaultsOnly, Category="Components")
	/** Behavior-tree brain component owned by this controller. */
	TObjectPtr<UBehaviorTreeComponent> BehaviorTreeComponent;
	UPROPERTY(EditDefaultsOnly, Category="Components")
	/** Blackboard component used by the behavior tree. */
	TObjectPtr<UBlackboardComponent> BlackboardComponent;
	UPROPERTY(EditDefaultsOnly, Category="Components")
	/** Component that reports target perception updates to this controller. */
	TObjectPtr<UAIPerceptionComponent> Perception;
	
	/** Initializes play-time controller state. */
	virtual void BeginPlay() override;
	
	/** Updates the active or remembered stimulus cache for a perception result. */
	UFUNCTION()
	virtual void TargetPerceptionInfoUpdated(const FActorPerceptionUpdateInfo& UpdateInfo);
	/** Removes forgotten targets from the remembered-stimulus cache. */
	UFUNCTION()
	virtual void TargetPerceptionForgotten(AActor* Actor);
	
	/** Returns the cached stimulus for an actor, asserting if no stimulus exists. */
	const FActorPerceptionUpdateInfo& GetActorStimuliChecked(const AActor* Actor) const;
	/** Returns the cached stimulus for an actor, or null when it has none. */
	const FActorPerceptionUpdateInfo* GetActorStimuli(const AActor* Actor) const;
	
	/** Returns the behavior tree currently running in the behavior component. */
	UBehaviorTree* GetBehaviourTree() const;

private:
	/** Most recent successful perception update. */
	TOptional<FActorPerceptionUpdateInfo> MostRecentActiveStimulus;
	/** Successful perception updates keyed by perception target identifier. */
	TMap<FPerceptionInstigatorId, FActorPerceptionUpdateInfo> ActiveStimuli;
	/** Most recent unsuccessful-but-remembered perception update. */
	TOptional<FActorPerceptionUpdateInfo> MostRecentRememberedStimulus;
	/** Remembered perception updates keyed by perception target identifier. */
	TMap<FPerceptionInstigatorId, FActorPerceptionUpdateInfo> RememberedStimuli;
};
