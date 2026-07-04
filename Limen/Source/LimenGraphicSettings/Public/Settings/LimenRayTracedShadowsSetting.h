// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenRayTracedShadowsSetting.generated.h"

/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenRayTracedShadowsSetting : public ULimenToggleSetting
{
	GENERATED_BODY()

public:
	ULimenRayTracedShadowsSetting();
	virtual bool CanEdit() const override;
	virtual void SetDefaults() override;

protected:
	virtual void ApplySettingImplementation(bool bUserRequest) override;

private:
	TArray<Limen::ModularSettings::FConsoleSettingPtr> SettingCVars;
	bool bCanEditOverride;
	
	void RayTracingSettingApplied(const ULimenSetting* Setting);
};
