// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "PuzzleHelpers.generated.h"


/** @brief Operations supported by puzzle condition graph nodes. */
UENUM()
enum class EPuzzleOp : uint8
{
	/** @brief True when all inputs are true. */
	And,
	/** @brief True when at least one input is true. */
	Or,
	/** @brief True when an odd number of inputs are true. */
	Xor,
	/** @brief True when at least Threshold inputs are true. */
	AtLeast,
	/** @brief True when inputs satisfy the configured timer behavior. */
	TimerGate,
};

/** A node in a puzzle's boolean evaluation graph. */
USTRUCT(BlueprintType)
struct LIMENMODULARPUZZLES_API FPuzzleConditionNode
{
	GENERATED_BODY()
	/** Identifier used to reference this node from other nodes or the puzzle output. */
	UPROPERTY(EditAnywhere)
	FName NodeId;
	/** Identifiers of input elements or graph nodes. */
	UPROPERTY(EditAnywhere)
	TArray<FName> InputIDs;

	/** Boolean operation applied to the input values. */
	UPROPERTY(EditAnywhere, Category="Node Logic")
	EPuzzleOp Operator = EPuzzleOp::And;
	/** Required number of true inputs when Operator is AtLeast. */
	UPROPERTY(EditAnywhere, Category="Node Logic", meta=(EditCondition="Operator==EPuzzleOp::AtLeast", EditConditionHides="true"))
	int32 Threshold = 0;
	/** Duration for which inputs must remain true before a timer gate fires. */
	UPROPERTY(EditAnywhere, Category="Node Logic", meta=(EditCondition="Operator==EPuzzleOp::TimerGate", EditConditionHides="true", ClampMin="0.0"))
	float Duration = 1.0f; // Seconds inputs must stay true
	/** Whether the timer gate remains true after firing until reset. */
	UPROPERTY(EditAnywhere, Category="Node Logic", meta=(EditCondition="Operator==EPuzzleOp::TimerGate", EditConditionHides="true"))
	bool bLatch = false; // Stay true once fired until reset
	/** Minimum time between timer-gate activations. */
	UPROPERTY(EditAnywhere, Category="Node Logic", meta=(EditCondition="Operator==EPuzzleOp::TimerGate", ClampMin="0.0", EditConditionHides="true"))
	float Cooldown = 0.0f; 
};

/** Runtime timing state for one timer-gate graph node. */
struct FTimerGateState
{
	/** World time when all inputs most recently became true, or -1 when inactive. */
	float TrueStartTime = -1.f;  // When inputs first became true
	/** World time at which this gate's output last turned true. */
	float LastOutputTime = -FLT_MAX;
	/** Whether a latched gate has fired. */
	bool  bLatched = false;
	/** Whether a hold-mode gate is currently producing a true output. */
	bool  bOutputActive = false;
};
