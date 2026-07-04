// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenValueSetting.h"
#include "LimenScreenPercentageSetting.generated.h"

/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenScreenPercentageSetting : public ULimenValueSetting
{
	GENERATED_BODY()

public:
	ULimenScreenPercentageSetting();
	virtual void SetDefaults() override;
	
protected:
	virtual void ApplySettingImplementation(bool bUserRequest) override;
	
private:
	Limen::ModularSettings::TConsoleSettingPtr<float> ScreenPercentageSetting;
};
