// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenDynamicDepthOfFieldSetting.generated.h"


struct FPostProcessSettings;
/** Toggles dynamic depth of field through post-process settings. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenDynamicDepthOfFieldSetting : public ULimenToggleSetting
{
	GENERATED_BODY()

public:
	/** Creates the dynamic depth-of-field setting. */
	ULimenDynamicDepthOfFieldSetting();
	/** Returns whether the setting must be reapplied when the active pawn changes. */
	virtual bool ShouldReApplyOnPawnChange() const override;
	
protected:
	/** Applies the current depth-of-field toggle state. */
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
};
