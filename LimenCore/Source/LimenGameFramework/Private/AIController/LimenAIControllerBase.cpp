// Copyright Face Software. All Rights Reserved.


#include "AIController/LimenAIControllerBase.h"

#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "Perception/AIPerceptionComponent.h"


ALimenAIControllerBase::ALimenAIControllerBase(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	bStartAILogicOnPossess = true;
	bStopAILogicOnUnposses = true;

	BrainComponent = BehaviorTreeComponent = CreateDefaultSubobject<UBehaviorTreeComponent>(TEXT("BehaviourTreeComponent"));
	Blackboard = BlackboardComponent = CreateDefaultSubobject<UBlackboardComponent>(TEXT("BlackboardComponent"));
	PerceptionComponent = Perception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("PerceptionComponent"));
}

void ALimenAIControllerBase::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	
	PerceptionComponent->OnTargetPerceptionForgotten.AddUniqueDynamic(this, &ThisClass::TargetPerceptionForgotten);
	PerceptionComponent->OnTargetPerceptionInfoUpdated.AddUniqueDynamic(this, &ThisClass::TargetPerceptionInfoUpdated);
}

void ALimenAIControllerBase::BeginPlay()
{
	Super::BeginPlay();
}

void ALimenAIControllerBase::TargetPerceptionInfoUpdated(const FActorPerceptionUpdateInfo& UpdateInfo)
{
	const FPerceptionInstigatorId& Id = UpdateInfo.TargetId;
	
	if (UpdateInfo.Stimulus.WasSuccessfullySensed())
	{
		MostRecentActiveStimulus = UpdateInfo;
		
		RememberedStimuli.Remove(Id);
		ActiveStimuli.Add(Id, UpdateInfo);
	}
	else
	{
		MostRecentRememberedStimulus = UpdateInfo;
		
		ActiveStimuli.Remove(Id);
		RememberedStimuli.Add(Id, UpdateInfo);
	}
}

void ALimenAIControllerBase::TargetPerceptionForgotten(AActor* Actor)
{
	for (auto It = RememberedStimuli.CreateIterator(); It; ++It)
	{
		const AActor* RememberedActor = It.Value().Target.Get();
		if (RememberedActor == Actor || RememberedActor == nullptr)
		{
			It.RemoveCurrent();
		}
	}
	
	if (MostRecentRememberedStimulus.IsSet() && (MostRecentRememberedStimulus.GetValue().Target == Actor || !MostRecentRememberedStimulus.GetValue().Target.IsValid()))
	{
		MostRecentRememberedStimulus.Reset();
	}
}

const FActorPerceptionUpdateInfo& ALimenAIControllerBase::GetActorStimuliChecked(const AActor* Actor) const
{
	const FActorPerceptionUpdateInfo* FoundStimulus = GetActorStimuli(Actor);
	checkf(FoundStimulus != nullptr, TEXT("GetActorStimuliChecked was called for an Actor, but no stimulus exists for them!"));
	return *FoundStimulus;
}

const FActorPerceptionUpdateInfo* ALimenAIControllerBase::GetActorStimuli(const AActor* Actor) const
{
	if (Actor)
	{
		for (const auto& Pair : ActiveStimuli)
		{
			if (Pair.Value.Target.Get() == Actor)
			{
				return &Pair.Value;
			}
		}
		for (const auto& Pair : RememberedStimuli)
		{
			if (Pair.Value.Target.Get() == Actor)
			{
				return &Pair.Value;
			}
		}
	}
	return nullptr;
}

UBehaviorTree* ALimenAIControllerBase::GetBehaviourTree() const
{
	return BehaviorTreeComponent->GetCurrentTree();
}

void ALimenAIControllerBase::ResumeBrainLogic(const FString& Reason)
{
	if (GetBrainComponent() == nullptr) { return; }
	GetBrainComponent()->ResumeLogic(Reason);
}

void ALimenAIControllerBase::PauseBrainLogic(const FString& Reason)
{
	if (GetBrainComponent() == nullptr) { return; }
	GetBrainComponent()->PauseLogic(Reason);
}

const FActorPerceptionUpdateInfo* ALimenAIControllerBase::GetMostRecentActiveStimulus() const
{
	return MostRecentActiveStimulus.GetPtrOrNull();
}

const FActorPerceptionUpdateInfo* ALimenAIControllerBase::GetMostRecentRememberedStimulus() const
{
	return MostRecentRememberedStimulus.GetPtrOrNull();
}
