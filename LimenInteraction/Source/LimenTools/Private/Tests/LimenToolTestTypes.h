// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Actors/LimenFlashlight.h"
#include "LimenToolTestTypes.generated.h"

/** Flashlight fixture exposing native state controls for lifecycle tests. */
UCLASS()
class ALimenTestFlashlight : public ALimenFlashlight
{
	GENERATED_BODY()

public:
	using ALimenFlashlight::GetLight;
	/** Sets whether this fixture starts active when play begins. */
	void SetStartActive(bool bValue) { bStartActive = bValue; }
	/** Number of active-state notifications recorded by this fixture. */
	int32 StateChanges = 0;
	/** Most recent active state reported to the fixture. */
	bool bLastActive = false;

	/** Records each active-state notification for assertions. */
	UFUNCTION()
	void RecordState(const bool bActive)
	{
		++StateChanges;
		bLastActive = bActive;
	}
};