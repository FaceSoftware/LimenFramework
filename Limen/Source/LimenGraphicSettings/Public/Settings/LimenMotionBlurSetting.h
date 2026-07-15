// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenValueSetting.h"
#include "LimenMotionBlurSetting.generated.h"

struct FPostProcessSettings;


/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenMotionBlurSetting : public ULimenValueSetting
{
	GENERATED_BODY()

public:
	ULimenMotionBlurSetting();
	virtual void SetDefaults() override;

protected:
	virtual void ApplySettingImplementation(const bool bUserRequest) override;

private:	
	void PostProcessSettingsEvaluate(FPostProcessSettings& Settings);
};
