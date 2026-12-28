// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CppClasses/LimenNotification.h"
#include "UObject/Object.h"
#include "LimenNotificationRuntimeTestTypes.generated.h"

/**
 * @brief Test recorder that captures notification titles broadcast by ULimenNotificationComponent.
 */
UCLASS()
class ULimenNotificationRuntimeRecorder : public UObject
{
	GENERATED_BODY()
public:
	/** @brief Titles of all notifications recorded so far, in broadcast order. */
	TArray<FString> Titles;
	/** @brief Records the title of a received notification. */
	UFUNCTION()
	void Record(const FNotificationParams& Params) { Titles.Add(Params.NotificationTitle.ToString()); }
};