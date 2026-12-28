// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LimenAsyncInputTestTypes.generated.h"

/**
 * @brief Test probe that counts timeout callbacks fired by async input actions.
 */
UCLASS(Transient)
class ULimenAsyncInputTestProbe : public UObject
{
	GENERATED_BODY()

public:
	/** @brief Number of times the timeout delegate has been invoked. */
	int32 Timeouts = 0;
	/** @brief Increments the timeout counter when an async input action times out. */
	UFUNCTION()
	void TimedOut() { ++Timeouts; }
};