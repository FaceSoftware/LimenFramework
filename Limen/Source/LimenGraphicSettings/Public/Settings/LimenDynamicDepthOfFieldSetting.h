// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenDynamicDepthOfFieldSetting.generated.h"


struct FPostProcessSettings;
/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenDynamicDepthOfFieldSetting : public ULimenToggleSetting
{
	GENERATED_BODY()

public:
	ULimenDynamicDepthOfFieldSetting();
	virtual bool ShouldReApplyOnPawnChange() const override;
	
protected:	
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
};
