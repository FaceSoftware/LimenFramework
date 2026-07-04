// Copyright © FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "BlueprintLibraries/LimenCoreStatics.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenGlobalIlluminationSetting.generated.h"

struct FPostProcessSettings;
/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenGlobalIlluminationSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()

public:
	ULimenGlobalIlluminationSetting();
	virtual void SetDefaults() override;
	
	EDynamicGlobalIlluminationMethod::Type GetAppliedGlobalIlluminationMethod() const;
	
protected:
	UPROPERTY(EditAnywhere, Category="Global Illumination Setting")
	FName LumenEntryId;
	UPROPERTY(EditAnywhere, Category="Global Illumination Setting")
	FName ScreenSpaceEntryId;
	UPROPERTY(EditAnywhere, Category="Global Illumination Setting")
	FName DisabledEntryId;
	
private:	
	void PostProcessSettingEvaluate(FPostProcessSettings& Settings);
};
