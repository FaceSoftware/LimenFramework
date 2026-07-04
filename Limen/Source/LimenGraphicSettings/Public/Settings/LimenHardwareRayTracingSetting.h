// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenHardwareRayTracingSetting.generated.h"

class ULimenGlobalIlluminationSetting;
class ULimenRayTracingSetting;
/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenHardwareRayTracingSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()

public:
	ULimenHardwareRayTracingSetting();
	virtual bool CanEdit() const override;
	virtual void SetDefaults() override;

protected:
	UPROPERTY(EditAnywhere, Category="Hardware Ray Tracing Setting")
	FName HardwareEntryId;
	UPROPERTY(EditAnywhere, Category="Hardware Ray Tracing Setting")
	FName SoftwareEntryId;
	
	virtual void ApplySettingImplementation(bool bUserRequest) override;

private:
	FSelectionSettingEntry NoneEntry;
	TArray<Limen::ModularSettings::FConsoleSettingPtr> SettingsCVars;
	bool bCanEditOverride;
	
	TWeakObjectPtr<ULimenRayTracingSetting> RTSetting;
	TWeakObjectPtr<ULimenGlobalIlluminationSetting> GISetting;
	
	void RayTracingSettingApplied(const ULimenSetting* Setting);
	void GlobalIlluminationSettingApplied(const ULimenSetting* Setting);
	
	FName ResolveNewValue() const;
	bool ResolveCanEdit();
};
