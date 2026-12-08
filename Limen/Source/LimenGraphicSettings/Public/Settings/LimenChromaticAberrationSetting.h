// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenValueSetting.h"
#include "LimenChromaticAberrationSetting.generated.h"


class APostProcessVolume;

/** Controls the chromatic-aberration intensity through post-process settings. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenChromaticAberrationSetting : public ULimenValueSetting
{
	GENERATED_BODY()

public:
	/** Creates the chromatic-aberration setting. */
	ULimenChromaticAberrationSetting();

protected:
	/** Initializes the default chromatic-aberration value. */
	virtual void SetDefaults() override;

private:
	/** Adds this setting's value to post-process evaluation. */
	void PostProcessSettingEvaluate(FPostProcessSettings& Settings);
};
