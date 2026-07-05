// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenCultureSetting.generated.h"

/**
 * 
 */
UCLASS()
class LIMENGAMESETTINGS_API ULimenCultureSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()
	
public:
	ULimenCultureSetting();
	virtual void SetDefaults() override;

protected:	
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
};
