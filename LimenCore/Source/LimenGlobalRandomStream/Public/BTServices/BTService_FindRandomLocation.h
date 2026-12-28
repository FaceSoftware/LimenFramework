// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTService_FindRandomLocation.generated.h"

/**
 * @brief Behavior-tree service that finds a random navigable point near an origin.
 * @deprecated Use an EQS query instead.
 */
UCLASS(meta=(DeprecatedNode, DeprecationMessage="Use an EQS query instead."))
class LIMENGLOBALRANDOMSTREAM_API UBTService_FindRandomLocation : public UBTService
{
	GENERATED_BODY()

public:
	/** @brief Creates the service with default search parameters. */
	UBTService_FindRandomLocation();
	/** @brief Initializes the output and origin blackboard key handling. */
	virtual void OnSearchStart(FBehaviorTreeSearchData& SearchData) override;
	/** @brief Searches for and stores a random reachable location. */
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

protected:
	/** @brief Maximum number of candidate locations to try. */
	UPROPERTY(EditAnywhere)
	int32 MaxAttempts;
	/** @brief Blackboard key receiving the found location. */
	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector OutLocation;
	/** @brief Blackboard key providing the search origin. */
	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector SearchOrigin;
	/** @brief Maximum search radius. */
	UPROPERTY(EditAnywhere)
	float MaxRadius;
	/** @brief Minimum search radius. */
	UPROPERTY(EditAnywhere)
	float MinRadius;
};
