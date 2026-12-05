#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LimenOnlineManagerTestTypes.generated.h"

UCLASS()
class ULimenOnlineManagerTestReceiver : public UObject
{
	GENERATED_BODY()

public:
	int32 Notifications = 0;

	UFUNCTION()
	void Notify() { ++Notifications; }
};