// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Managers/LimenObjective.h"
#include "LimenObjectiveTestTypes.generated.h"

/** @brief Objective test double that counts lifecycle callbacks. */
UCLASS(Transient)
class ALimenTestObjective : public ALimenObjective
{
	GENERATED_BODY()

public:
	/** @brief Sets stable authored identity and display text for assertions. */
	ALimenTestObjective()
	{
		UniqueName = TEXT("TestObjective");
		Title = FText::FromString(TEXT("Test title"));
		Description = FText::FromString(TEXT("Test description"));
	}

	/** @brief Invokes the protected completion path for lifecycle tests. */
	void CompleteForTest() { CompleteObjective(); }
	/** @brief Number of times the objective-start callback has run. */
	int32 StartedCount = 0;
	/** @brief Number of times the objective-completed callback has run. */
	int32 CompletedCount = 0;

protected:
	/** @brief Counts starts delivered by the base objective lifecycle. */
	virtual void ObjectiveStarted_Implementation(APlayerController* Controller, APawn* Pawn) override { ++StartedCount; }
	/** @brief Counts completions delivered by the base objective lifecycle. */
	virtual void ObjectiveCompleted_Implementation(APlayerController* Controller, APawn* Pawn) override { ++CompletedCount; }
};