// Copyright Face Software. All Rights Reserved.


#include "BTTasks/ChasePlayer.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"

UChasePlayer::UChasePlayer()
{
	NodeName = TEXT("Chase Player");
}

EBTNodeResult::Type UChasePlayer::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (const EBTNodeResult::Type ParentResult = Super::ExecuteTask(OwnerComp, NodeMemory);
		ParentResult != EBTNodeResult::Succeeded)
	{
		return ParentResult;
	}

	AAIController* Controller = OwnerComp.GetAIOwner();
	if (!IsValid(Controller) || !IsValid(Controller->GetPawn()))
	{
		return EBTNodeResult::Type::Failed;
	}

	AActor* Player = UGameplayStatics::GetPlayerPawn(&OwnerComp, PlayerId);
	if (!IsValid(Player))
	{
		return EBTNodeResult::Type::Failed;
	}
	
	const EPathFollowingRequestResult::Type Result = Controller->MoveToActor(Player, 1.f, false, true, true, nullptr, true);
	if (Result == EPathFollowingRequestResult::Failed)
	{
		return EBTNodeResult::Failed;
	}

	if (Result == EPathFollowingRequestResult::AlreadyAtGoal)
	{
		return EBTNodeResult::Succeeded;
	}

	WaitForMessage(OwnerComp, UBrainComponent::AIMessage_MoveFinished, Controller->GetCurrentMoveRequestID());
	return EBTNodeResult::InProgress;
}

EBTNodeResult::Type UChasePlayer::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (AAIController* Controller = OwnerComp.GetAIOwner(); IsValid(Controller))
	{
		Controller->StopMovement();
	}

	return EBTNodeResult::Aborted;
}
