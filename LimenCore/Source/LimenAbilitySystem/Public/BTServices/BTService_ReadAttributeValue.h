// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTService_ReadAttributeValue.generated.h"


UENUM()
/** Selects the scale used to represent an attribute value in the blackboard. */
enum class EReadAttributeMethod
{
	/** Reads the attribute's unscaled value within its minimum and maximum bounds. */
	Literal,
	/** Reads the attribute as a normalized value from zero to one. */
	Fraction,
	/** Reads the attribute as a percentage from zero to one hundred. */
	Percentage,
};

/** Periodically reads an attribute and writes its value in the selected scale. */
UCLASS()
class LIMENABILITYSYSTEM_API UBTService_ReadAttributeValue : public UBTService
{
	GENERATED_BODY()

public:
	/** Creates the service; the default output scale is a normalized fraction. */
	UBTService_ReadAttributeValue();
	/** Resolves the selected blackboard keys against the behavior tree asset. */
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	/** Handles the service becoming relevant to the active tree branch. */
	virtual void OnBecomeRelevant(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	/** Reads the selected attribute and writes its value to the output key. */
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

protected:
	/** Blackboard object key containing the attribute instance. */
	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector AttributeInstanceKey;
	/** Float blackboard key receiving the converted attribute value. */
	UPROPERTY(EditAnywhere)
	FBlackboardKeySelector KeyToStoreValue;
	/** Chooses literal, normalized fraction, or percentage output. */
	UPROPERTY(EditAnywhere)
	EReadAttributeMethod ReadValueMethod;
	
};
