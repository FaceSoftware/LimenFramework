// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenValueSetting.h"
#include "LimenFramesPerSecondLimitSetting.generated.h"


/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenFramesPerSecondLimitSetting : public ULimenValueSetting
{
	GENERATED_BODY()

public:
	ULimenFramesPerSecondLimitSetting();
	virtual void SetDefaults() override;
	
protected:
	UPROPERTY(EditAnywhere, Category="FPS Limit Setting")
	FFloatRange FPSRange;
	
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
	
private:
	FFloatRange	MinClampRange;
};
