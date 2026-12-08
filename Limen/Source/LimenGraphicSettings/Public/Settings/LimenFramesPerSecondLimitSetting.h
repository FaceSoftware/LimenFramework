// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenValueSetting.h"
#include "LimenFramesPerSecondLimitSetting.generated.h"


/** Sets the maximum frame rate using a configurable range. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenFramesPerSecondLimitSetting : public ULimenValueSetting
{
	GENERATED_BODY()

public:
	/** Creates the frame-rate-limit setting. */
	ULimenFramesPerSecondLimitSetting();
	/** Initializes the frame-rate range and default value. */
	virtual void SetDefaults() override;
	
protected:
	/** Inclusive range of frame-rate values available to the user. */
	UPROPERTY(EditAnywhere, Category="FPS Limit Setting")
	FFloatRange FPSRange;

	/** Applies the selected maximum frame rate. */
	virtual void ApplySettingImplementation(const bool bUserRequest) override;

private:
	/** Range used to clamp values accepted by this setting. */
	FFloatRange	MinClampRange;
};
