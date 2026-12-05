// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Actors/LimenFlashlight.h"
#include "LimenToolTestTypes.generated.h"

UCLASS()
class ALimenTestFlashlight : public ALimenFlashlight
{
	GENERATED_BODY()

public:
	using ALimenFlashlight::GetLight;
	void SetStartActive(bool bValue) { bStartActive = bValue; }
	int32 StateChanges = 0;
	bool bLastActive = false;

	UFUNCTION()
	void RecordState(const bool bActive)
	{
		++StateChanges;
		bLastActive = bActive;
	}
};