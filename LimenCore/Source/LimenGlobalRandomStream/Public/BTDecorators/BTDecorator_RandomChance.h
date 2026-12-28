// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "BehaviorTree/ValueOrBBKey.h"
#include "BTDecorator_RandomChance.generated.h"


struct FValueOrBBKey_Float;
/**
 * @brief Generates a random value in a [0, 1] range.
 * Succeeds if the generated random value is below or equal to ChanceToSucceedBlackboardKey, fails otherwise.
 */
UCLASS()
class LIMENGLOBALRANDOMSTREAM_API UBTDecorator_RandomChance : public UBTDecorator
{
	GENERATED_BODY()

public:
	/** @brief Creates the decorator with default chance and range values. */
	UBTDecorator_RandomChance();
	/** @brief Evaluates the random chance condition. */
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;

protected:
	/** @brief Chance threshold, optionally read from a blackboard key. */
	UPROPERTY(EditAnywhere)
	FValueOrBBKey_Float ChanceToSucceedBlackboardKey;
	/**
	 * @brief Lower bound of the random value sampled for the chance check.
	 */
	UPROPERTY(EditAnywhere)
	float MinRandomValueRange;
	/**
	 * @brief Upper bound of the random value sampled for the chance check.
	 */
	UPROPERTY(EditAnywhere)
	float MaxRandomValueRange;
};
