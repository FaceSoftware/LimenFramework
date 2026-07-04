// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenDisplayMonitorSetting.generated.h"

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

protected:
	UPROPERTY(EditAnywhere, Category="Display Monitor Setting")
	FText MonitorDescriptionTextFormat;
	UPROPERTY(EditAnywhere, Category="Display Monitor Setting")
	FText PrimaryMonitorDescriptionTextFormat;
	
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
	
};
