// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "ChasePlayer.generated.h"

/** Behavior-tree task that issues a move request toward a player pawn. */
UCLASS()
class LIMENAI_API UChasePlayer : public UBTTaskNode
{
	GENERATED_BODY()

public:
	/** Sets the task's display name. */
	UChasePlayer();
	/** Requests movement toward the configured player and remains in progress until the move finishes. */
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	/** Stops the AI owner's movement when the task is aborted. */
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

private:
	/** Player index passed to the gameplay statics player-pawn lookup. */
	UPROPERTY(EditAnywhere)
	uint32 PlayerId = 0;
};
