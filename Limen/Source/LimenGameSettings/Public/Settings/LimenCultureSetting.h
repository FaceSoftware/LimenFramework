// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenCultureSetting.generated.h"

/** Selection setting that exposes available game localization cultures. */
UCLASS()
class LIMENGAMESETTINGS_API ULimenCultureSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()
	
public:
	/** Initializes the culture setting's display metadata. */
	ULimenCultureSetting();
	/** Populates choices from available game cultures and selects the current culture. */
	virtual void SetDefaults() override;

protected:	
	/** Applies the selected culture as the process's current localization culture. */
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
};
