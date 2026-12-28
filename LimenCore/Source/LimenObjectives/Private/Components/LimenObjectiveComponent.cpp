// Copyright Face Software. All Rights Reserved.


#include "Components/LimenObjectiveComponent.h"

#include "LogMacros/LimenLogMacros.h"
#include "LogMacros/LimenObjectivesLogMacros.h"


ULimenObjectiveComponent::ULimenObjectiveComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool ULimenObjectiveComponent::TrackObjective(ALimenObjective* NewObjective)
{
	check(NewObjective)
	
	if (ObjectiveAlreadyExist(NewObjective))
	{
		LIMEN_LOG(LogLimenObjectives, Warning, this, TEXT("Attempted to add a duplicate objective"))
		return false;
	}

	ObjectivesList.Push(NewObjective);
	BindObjectiveDelegates(NewObjective);

	OnNewObjectiveAdded.Broadcast(NewObjective);

	LIMEN_LOG(LogLimenObjectives, Log, this, TEXT("Added new objective"))
	return true;
}

bool ULimenObjectiveComponent::IsTrackingObjective(ALimenObjective* Test) const
{
	return ObjectivesList.Contains(Test);
}

void ULimenObjectiveComponent::LoadObjectives(const TArray<ALimenObjective*>& InObjectives)
{
	// Copy first: InObjectives may alias ObjectivesList, which ResetObjectives empties
	const TArray<ALimenObjective*> NewObjectives = InObjectives;
	ResetObjectives();
	
	ObjectivesList.Reserve(NewObjectives.Num());
	
	for (ALimenObjective* Objective : NewObjectives)
	{
		if (Objective == nullptr)
		{
			continue;
		}

		ObjectivesList.AddUnique(Objective);
		BindObjectiveDelegates(Objective);
	}
	
	OnObjectivesLoaded.Broadcast(this);
}

const TArray<ALimenObjective*>& ULimenObjectiveComponent::GetObjectives() const
{
	return ObjectivesList;
}

void ULimenObjectiveComponent::UntrackObjective(ALimenObjective* NewObjective)
{
	if (NewObjective == nullptr)
	{
		return;
	}

	if (ObjectivesList.Remove(NewObjective) > 0)
	{
		UnbindObjectiveDelegates(NewObjective);
		OnObjectivesUntracked.Broadcast(NewObjective);
	}
}

void ULimenObjectiveComponent::ResetObjectives()
{
	// Empty the list before broadcasting so listeners observe the objectives as untracked
	const TArray<ALimenObjective*> UntrackedObjectives = MoveTemp(ObjectivesList);

	for (ALimenObjective* Objective : UntrackedObjectives)
	{
		if (IsValid(Objective))
		{
			UnbindObjectiveDelegates(Objective);
			OnObjectivesUntracked.Broadcast(Objective);
		}
	}
}

bool ULimenObjectiveComponent::ObjectiveAlreadyExist(const ALimenObjective* InTest) const
{
	check(InTest)
	
	for (const auto Objective : ObjectivesList)
	{
		if (Objective == InTest)
			return true;
	}

	return false;
}

void ULimenObjectiveComponent::BindObjectiveDelegates(ALimenObjective* Objective)
{
	Objective->OnObjectiveUpdated.AddUniqueDynamic(this, &ThisClass::ObjectiveUpdated);
	Objective->OnObjectiveCompleted.AddUniqueDynamic(this, &ThisClass::ObjectiveCompleted);
}

void ULimenObjectiveComponent::UnbindObjectiveDelegates(ALimenObjective* Objective)
{
	Objective->OnObjectiveUpdated.RemoveDynamic(this, &ThisClass::ObjectiveUpdated);
	Objective->OnObjectiveCompleted.RemoveDynamic(this, &ThisClass::ObjectiveCompleted);
}

void ULimenObjectiveComponent::ObjectiveUpdated(ALimenObjective* InObjective, const FObjectiveData& NewData)
{
	OnObjectiveUpdated.Broadcast(InObjective);
}

void ULimenObjectiveComponent::ObjectiveCompleted(ALimenObjective* InObjective, const FObjectiveData& NewData)
{
	OnObjectiveCompleted.Broadcast(InObjective);
}
