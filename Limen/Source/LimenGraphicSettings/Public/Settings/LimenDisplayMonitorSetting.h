// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenDisplayMonitorSetting.generated.h"

class ULimenWindowModeSetting;
struct FDisplayMetrics;
struct FMonitorInfo;
/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenDisplayMonitorSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()

public:
	ULimenDisplayMonitorSetting();
	virtual bool CanEdit() const override;
	virtual void SetDefaults() override;
	virtual void PostDataLoaded() override;

protected:
	UPROPERTY(EditAnywhere, Category="Display Monitor Setting")
	FText MonitorDescriptionTextFormat;
	UPROPERTY(EditAnywhere, Category="Display Monitor Setting")
	FText PrimaryMonitorDescriptionTextFormat;
	UPROPERTY(EditAnywhere, Category="Display Monitor Setting")
	bool bAllowEditIfWindowed;
#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="Display Monitor Setting")
	bool bApplySettingInEditor;
#endif
	
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
	
private:
	friend struct FLimenDisplayMonitorTestAccess;
	static const FMonitorInfo* ResolveMonitor(const FDisplayMetrics& DisplayMetrics, FName MonitorId);
	static bool CanMoveGameWindow();

	TWeakObjectPtr<ULimenWindowModeSetting> WindowModeSetting;
	bool bCanEditOverride;
	
	void WindowModeSettingApplied(const ULimenSetting* Setting);
};
