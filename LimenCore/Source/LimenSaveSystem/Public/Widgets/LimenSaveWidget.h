// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenWidget.h"
#include "LimenSaveWidget.generated.h"

/** @brief Widget displayed by the save subsystem during save operations. */
UCLASS()
class LIMENSAVESYSTEM_API ULimenSaveWidget : public ULimenWidget
{
	GENERATED_BODY()

	friend class ULimenSaveSubsystem;

public:

protected:
	/** @brief Blueprint event fired when saving starts. */
	UFUNCTION(BlueprintImplementableEvent)
	void SaveStarted();
	/** @brief Blueprint event fired when saving finishes. */
	UFUNCTION(BlueprintImplementableEvent)
	void SaveFinished();

private:
};
