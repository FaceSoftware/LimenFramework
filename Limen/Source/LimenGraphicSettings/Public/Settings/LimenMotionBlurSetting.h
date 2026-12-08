// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenValueSetting.h"
#include "LimenMotionBlurSetting.generated.h"

struct FPostProcessSettings;


/** Controls motion-blur intensity through post-process settings. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenMotionBlurSetting : public ULimenValueSetting
{
	GENERATED_BODY()

public:
	/** Creates the motion-blur setting. */
	ULimenMotionBlurSetting();
	/** Initializes the default motion-blur value. */
	virtual void SetDefaults() override;

protected:
	/** Applies the selected motion-blur value. */
	virtual void ApplySettingImplementation(const bool bUserRequest) override;

private:
	/** Adds this setting's motion-blur contribution to post-process evaluation. */
	void PostProcessSettingsEvaluate(FPostProcessSettings& Settings);
};
