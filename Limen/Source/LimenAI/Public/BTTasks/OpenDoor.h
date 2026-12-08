// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "OpenDoor.generated.h"

/** Behavior-tree task that opens a closed door referenced by a blackboard key. */
UCLASS()
class LIMENAI_API UOpenDoor : public UBTTaskNode
{
	GENERATED_BODY()

public:
	/** Sets the task's display name and restricts the door key to object values. */
	UOpenDoor();
	/** Opens the selected door using the owning AI controller and pawn. */
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

private:
	friend struct FLimenAITestAccess;
	/** Blackboard object key containing the door to open. */
	UPROPERTY(EditAnywhere, Category="Blackboard")
	FBlackboardKeySelector DoorActor;
};
