// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenRayTracingSetting.generated.h"


/** Toggles ray tracing and applies its associated console variables. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenRayTracingSetting : public ULimenToggleSetting
{
	GENERATED_BODY()
	
public:
	/** Creates the ray-tracing setting. */
	ULimenRayTracingSetting();
	/** Returns whether ray tracing can currently be changed. */
	virtual bool CanEdit() const override;
	/** Initializes the default ray-tracing state. */
	virtual void SetDefaults() override;

protected:
	/** Applies the selected ray-tracing state. */
	virtual void ApplySettingImplementation(bool bUserRequest) override;

private:
	/** Console-variable handles for the active ray-tracing configuration. */
	TArray<Limen::ModularSettings::FConsoleSettingPtr> SettingsCVars;
};
