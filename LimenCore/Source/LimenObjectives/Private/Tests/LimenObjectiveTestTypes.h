// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Managers/LimenObjective.h"
#include "LimenObjectiveTestTypes.generated.h"

UCLASS(Transient)
class ALimenTestObjective : public ALimenObjective
{
	GENERATED_BODY()

public:
	ALimenTestObjective()
	{
		UniqueName = TEXT("TestObjective");
		Title = FText::FromString(TEXT("Test title"));
		Description = FText::FromString(TEXT("Test description"));
	}

	void CompleteForTest() { CompleteObjective(); }
	int32 StartedCount = 0;
	int32 CompletedCount = 0;

protected:
	virtual void ObjectiveStarted_Implementation(APlayerController* Controller, APawn* Pawn) override { ++StartedCount; }
	virtual void ObjectiveCompleted_Implementation(APlayerController* Controller, APawn* Pawn) override { ++CompletedCount; }
};