// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LimenAsyncInputTestTypes.generated.h"

UCLASS(Transient)
class ULimenAsyncInputTestProbe : public UObject
{
	GENERATED_BODY()

public:
	int32 Timeouts = 0;
	UFUNCTION()
	void TimedOut() { ++Timeouts; }
};