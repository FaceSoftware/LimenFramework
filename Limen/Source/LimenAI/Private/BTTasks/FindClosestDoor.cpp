// Copyright Face Software. All Rights Reserved.


#include "BTTasks/FindClosestDoor.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BlueprintLibraries/LimenMath.h"
#include "Components/Interaction/LimenInteractionComponent.h"
#include "Components/Interaction/LimenProximityInteractionComponent.h"
#include "Doors/LimenDoorBase.h"


EBTNodeResult::Type UFindClosestDoor::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (const EBTNodeResult::Type ParentResult = Super::ExecuteTask(OwnerComp, NodeMemory);
		ParentResult != EBTNodeResult::Succeeded)
	{
		return ParentResult;
	}

	UBlackboardComponent* BlackboardComponent = OwnerComp.GetBlackboardComponent();
	if (BlackboardComponent == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	const AAIController* Controller = OwnerComp.GetAIOwner();
	const APawn* Pawn = IsValid(Controller) ? Controller->GetPawn() : nullptr;
	if (!IsValid(Pawn))
	{
		return EBTNodeResult::Failed;
	}

	UActorComponent* Component = Pawn->GetComponentByClass(ULimenInteractionComponent::StaticClass());
	if (Component == nullptr)
	{
		return EBTNodeResult::Failed;
	}

	const auto* InteractionComponent = Cast<ULimenProximityInteractionComponent>(Component);
	if (!IsValid(InteractionComponent))
	{
		return EBTNodeResult::Failed;
	}
	
	TArray<AActor*> Candidates = InteractionComponent->GetAllInteractableActorsInRange().Array();
	Candidates.RemoveAll([Pawn](const AActor* Candidate)
	{
		return !IsValid(Candidate) || Candidate->GetWorld() != Pawn->GetWorld();
	});
	AActor* TempClosestDoor = ULimenMath::GetClosestActorOfClassTo(Pawn->GetActorLocation(), Candidates, ALimenDoorBase::StaticClass());
	ALimenDoorBase* ClosestDoor = Cast<ALimenDoorBase>(TempClosestDoor);
	
	BlackboardComponent->SetValueAsObject(DoorActor.SelectedKeyName, ClosestDoor);
	return ClosestDoor != nullptr ? EBTNodeResult::Succeeded : EBTNodeResult::Failed;
}
