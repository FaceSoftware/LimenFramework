// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenHardwareRayTracingSetting.generated.h"

class ULimenGlobalIlluminationSetting;
class ULimenRayTracingSetting;
/** Selects hardware or software ray tracing subject to related setting support. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenHardwareRayTracingSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()

public:
	/** Creates the hardware-ray-tracing setting. */
	ULimenHardwareRayTracingSetting();
	/** Returns whether hardware ray tracing can currently be changed. */
	virtual bool CanEdit() const override;
	/** Populates hardware and software ray-tracing choices. */
	virtual void SetDefaults() override;

protected:
	/** Selection identifier for hardware ray tracing. */
	UPROPERTY(EditAnywhere, Category="Hardware Ray Tracing Setting")
	FName HardwareEntryId;
	/** Selection identifier for software ray tracing. */
	UPROPERTY(EditAnywhere, Category="Hardware Ray Tracing Setting")
	FName SoftwareEntryId;
	
	/** Applies the selected ray-tracing mode and associated console variables. */
	virtual void ApplySettingImplementation(bool bUserRequest) override;

private:
	/** Selection entry representing the unavailable or disabled option. */
	FSelectionSettingEntry NoneEntry;
	/** Console-variable handles for the active ray-tracing mode. */
	TArray<Limen::ModularSettings::FConsoleSettingPtr> SettingsCVars;
	/** Cached editability override derived from related settings. */
	bool bCanEditOverride;
	
	/** Related ray-tracing setting used to determine editability. */
	TWeakObjectPtr<ULimenRayTracingSetting> RTSetting;
	/** Related global-illumination setting used to determine editability. */
	TWeakObjectPtr<ULimenGlobalIlluminationSetting> GISetting;
	
	/** Updates editability after the ray-tracing setting is applied. */
	void RayTracingSettingApplied(const ULimenSetting* Setting);
	/** Updates editability after the global-illumination setting is applied. */
	void GlobalIlluminationSettingApplied(const ULimenSetting* Setting);
	/** Recalculates whether this setting is editable based on platform and related modes. */
	bool ResolveCanEdit();
};
