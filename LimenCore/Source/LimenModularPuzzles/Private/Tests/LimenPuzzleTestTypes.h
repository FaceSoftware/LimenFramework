// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Components/LimenPuzzleController.h"
#include "LimenPuzzleTestTypes.generated.h"

UCLASS(Transient)
class ULimenTestPuzzleController : public ULimenPuzzleController
{
	GENERATED_BODY()

public:
	void Configure(UPuzzleDefinition* Definition) { PuzzleDefinition = Definition; }
	void RecomputeForTest() { AnyPuzzleElementChanged(); }
	int32 StateChangeCount = 0;
	bool bLastSolved = false;

	UFUNCTION()
	void RecordState(bool bInSolved)
	{
		++StateChangeCount;
		bLastSolved = bInSolved;
	}
};