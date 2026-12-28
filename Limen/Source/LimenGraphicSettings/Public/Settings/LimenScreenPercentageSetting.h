// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenValueSetting.h"
#include "LimenScreenPercentageSetting.generated.h"

/** Controls the rendered screen percentage. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenScreenPercentageSetting : public ULimenValueSetting
{
	GENERATED_BODY()

public:
	/** Creates the screen-percentage setting. */
	ULimenScreenPercentageSetting();
	/** Initializes the configured screen-percentage range and default value. */
	virtual void SetDefaults() override;
	
protected:
	/** Applies the selected screen percentage. */
	virtual void ApplySettingImplementation(bool bUserRequest) override;
	
private:
	/** Handle to the screen-percentage console variable. */
	Limen::ModularSettings::TConsoleSettingPtr<float> ScreenPercentageSetting;
};
