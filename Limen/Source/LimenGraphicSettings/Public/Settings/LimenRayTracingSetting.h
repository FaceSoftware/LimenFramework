// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenRayTracingSetting.generated.h"


/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenRayTracingSetting : public ULimenToggleSetting
{
	GENERATED_BODY()
	
public:	
	ULimenRayTracingSetting();
	virtual bool CanEdit() const override;
	virtual void SetDefaults() override;

protected:
	virtual void ApplySettingImplementation(bool bUserRequest) override;

private:
	TArray<Limen::ModularSettings::FConsoleSettingPtr> SettingsCVars;
};
