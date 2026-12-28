// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenRayTracedShadowsSetting.generated.h"

/** Toggles ray-traced shadows when ray tracing is available. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenRayTracedShadowsSetting : public ULimenToggleSetting
{
	GENERATED_BODY()

public:
	/** Creates the ray-traced-shadows setting. */
	ULimenRayTracedShadowsSetting();
	/** Returns whether ray-traced shadows can currently be changed. */
	virtual bool CanEdit() const override;
	/** Initializes the default ray-traced-shadow state. */
	virtual void SetDefaults() override;

protected:
	/** Applies the selected ray-traced-shadow state. */
	virtual void ApplySettingImplementation(bool bUserRequest) override;

private:
	/** Console-variable handles for the ray-traced-shadow configuration. */
	TArray<Limen::ModularSettings::FConsoleSettingPtr> SettingCVars;
	/** Cached editability override derived from ray-tracing support. */
	bool bCanEditOverride;
	
	/** Updates editability after the general ray-tracing setting is applied. */
	void RayTracingSettingApplied(const ULimenSetting* Setting);
};
