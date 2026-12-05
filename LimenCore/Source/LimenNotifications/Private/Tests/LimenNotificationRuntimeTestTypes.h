// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CppClasses/LimenNotification.h"
#include "UObject/Object.h"
#include "LimenNotificationRuntimeTestTypes.generated.h"

UCLASS()
class ULimenNotificationRuntimeRecorder : public UObject
{
	GENERATED_BODY()
public:
	TArray<FString> Titles;
	UFUNCTION()
	void Record(const FNotificationParams& Params) { Titles.Add(Params.NotificationTitle.ToString()); }
};