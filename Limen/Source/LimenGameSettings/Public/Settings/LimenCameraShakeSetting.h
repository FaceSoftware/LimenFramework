// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "Templates/SubclassOf.h"
#include "LimenCameraShakeSetting.generated.h"


class UCameraModifier;
/** Toggle setting that enables or disables the player's camera-shake modifier. */
UCLASS()
class LIMENGAMESETTINGS_API ULimenCameraShakeSetting : public ULimenToggleSetting
{
	GENERATED_BODY()

public:	
	/** Initializes the setting and its default camera-shake modifier class. */
	ULimenCameraShakeSetting();

protected:
	/**
	 * @brief The camera modifier class used for managing camera shake effects.
	 */
	UPROPERTY(EditAnywhere, Category="Camera Shake Setting")
	TSubclassOf<UCameraModifier> CameraShakeModifierClass;
	
	/** Applies the toggle to the current player's camera-shake modifier, if available. */
	virtual void ApplySettingImplementation(bool bUserRequest = false) override;

private:
};
