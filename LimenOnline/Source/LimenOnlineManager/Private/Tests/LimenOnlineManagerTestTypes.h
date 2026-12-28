#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LimenOnlineManagerTestTypes.generated.h"

/** @brief Test receiver that counts notification invocations. */
UCLASS()
class ULimenOnlineManagerTestReceiver : public UObject
{
	GENERATED_BODY()

public:
	/** @brief Number of times the test notification has been received. */
	int32 Notifications = 0;

	/** @brief Increments the notification count for test assertions. */
	UFUNCTION()
	void Notify() { ++Notifications; }
};