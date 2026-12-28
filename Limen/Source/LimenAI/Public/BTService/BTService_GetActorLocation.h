// Copyright © FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTService_GetActorLocation.generated.h"

/** Behavior-tree service that writes a selected actor's location to the blackboard. */
UCLASS()
class LIMENAI_API UBTService_GetActorLocation : public UBTService
{
	GENERATED_BODY()

public:
	/** Configures the actor and vector blackboard key filters. */
	UBTService_GetActorLocation();
	/** Resolves the selected blackboard keys when the search starts. */
	virtual void OnSearchStart(FBehaviorTreeSearchData& SearchData) override;
	/** Updates the output vector from the selected target actor, clearing it if invalid. */
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

protected:
	/** Blackboard vector key that receives the target's world location. */
	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector OutLocation;
	/** Blackboard object key containing the target actor. */
	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector Target;

private:
	friend struct FLimenAITestAccess;
};
