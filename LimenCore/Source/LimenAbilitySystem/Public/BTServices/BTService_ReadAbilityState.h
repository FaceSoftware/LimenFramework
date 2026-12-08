// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTService_ReadAbilityState.generated.h"

/** Periodically writes an active ability's active state to a blackboard Boolean. */
UCLASS()
class LIMENABILITYSYSTEM_API UBTService_ReadAbilityState : public UBTService
{
	GENERATED_BODY()

public:
	/** Creates the service and enables relevance and tick notifications. */
	UBTService_ReadAbilityState();
	/** Resolves the selected blackboard keys against the behavior tree asset. */
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	/** Handles the service becoming relevant to the active tree branch. */
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	/** Reads the ability state and stores it in the configured Boolean key. */
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

protected:
	/** Blackboard object key containing the active ability instance. */
	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector KeyToStoreValue;
	/** Boolean key receiving whether the selected ability is active. */
	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector AbilityInstanceKey;
};
