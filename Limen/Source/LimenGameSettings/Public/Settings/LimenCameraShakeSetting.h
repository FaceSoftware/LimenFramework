// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "Templates/SubclassOf.h"
#include "LimenCameraShakeSetting.generated.h"


class UCameraModifier;
/**
 * 
 */
UCLASS()
class LIMENGAMESETTINGS_API ULimenCameraShakeSetting : public ULimenToggleSetting
{
	GENERATED_BODY()

public:	
	ULimenCameraShakeSetting();

protected:
	/**
	 * @brief The camera modifier class used for managing camera shake effects.
	 */
	UPROPERTY(EditAnywhere, Category="Camera Shake Setting")
	TSubclassOf<UCameraModifier> CameraShakeModifierClass;
	
	virtual void ApplySettingImplementation(bool bUserRequest = false) override;

private:
};
