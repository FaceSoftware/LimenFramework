// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Components/LimenPuzzleController.h"
#include "LimenPuzzleTestTypes.generated.h"

/** @brief Puzzle controller test double exposing setup and recording state-change notifications. */
UCLASS(Transient)
class ULimenTestPuzzleController : public ULimenPuzzleController
{
	GENERATED_BODY()

public:
	/** @brief Assigns the puzzle definition used by the controller. */
	void Configure(UPuzzleDefinition* Definition) { PuzzleDefinition = Definition; }
	/** @brief Requests a controller recomputation through the element-change path. */
	void RecomputeForTest() { AnyPuzzleElementChanged(); }
	/** @brief Number of puzzle state-change notifications recorded. */
	int32 StateChangeCount = 0;
	/** @brief Most recently reported solved state. */
	bool bLastSolved = false;

	/** @brief Stores each replicated state change for test assertions. */
	UFUNCTION()
	void RecordState(bool bInSolved)
	{
		++StateChangeCount;
		bLastSolved = bInSolved;
	}
};