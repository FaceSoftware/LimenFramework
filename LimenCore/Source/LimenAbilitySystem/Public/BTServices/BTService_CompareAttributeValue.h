// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BehaviorTree/ValueOrBBKey.h"
#include "BTService_CompareAttributeValue.generated.h"


enum class ELimenComparisonOperator : uint8;

/** Writes whether a blackboard attribute's current value matches a configured comparison. */
UCLASS()
class LIMENABILITYSYSTEM_API UBTService_CompareAttributeValue : public UBTService
{
	GENERATED_BODY()

public:
	/** Creates the service and configures the attribute key as an object and the result key as Boolean. */
	UBTService_CompareAttributeValue();

	/** Resolves the selected keys against the behavior tree's blackboard. */
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

protected:
	/** Blackboard object key containing the attribute instance to inspect. */
	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector AttributeInstance;
	/** Literal or blackboard float used as the right-hand comparison operand. */
	UPROPERTY(EditAnywhere)
	FValueOrBBKey_Float ValueToCompareAgainst;
	/** Relational operation applied to the attribute and comparison values. */
	UPROPERTY(EditAnywhere)
	ELimenComparisonOperator ComparisonOperator;
	/** Boolean blackboard key receiving the comparison result. */
	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector ComparisonResult;
	
	/** Runs the comparison when the service begins searching, if configured to do so. */
	virtual void OnSearchStart(FBehaviorTreeSearchData& SearchData) override;
	/** Compares the selected attribute with the configured operand and stores the result. */
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};
