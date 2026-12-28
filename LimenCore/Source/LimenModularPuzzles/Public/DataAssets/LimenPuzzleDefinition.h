// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Utils/PuzzleHelpers.h"
#include "LimenPuzzleDefinition.generated.h"


/** @brief Data asset defining puzzle elements, evaluation nodes, and the output node. */
UCLASS()
class LIMENMODULARPUZZLES_API UPuzzleDefinition : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Initializes the output identifier to NAME_None. */
	UPuzzleDefinition()
	{
		OutputId = NAME_None;
	}

	/** @brief Element identifiers referenced as inputs by the evaluation graph. */
	UPROPERTY(EditAnywhere)
	TArray<FName> PuzzleElementIds;
	/** @brief Boolean condition nodes used to evaluate the puzzle. */
	UPROPERTY(EditAnywhere)
	TArray<FPuzzleConditionNode> Graph;
	/** @brief Identifier of the graph node whose value determines completion. */
	UPROPERTY(EditAnywhere)
	FName OutputId;
};
