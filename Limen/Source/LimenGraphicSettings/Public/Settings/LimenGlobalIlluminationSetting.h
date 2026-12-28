// Copyright © FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "BlueprintLibraries/LimenCoreStatics.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenGlobalIlluminationSetting.generated.h"

struct FPostProcessSettings;
/** Selects the dynamic global-illumination method and applies its post-process state. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenGlobalIlluminationSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()

public:
	/** Creates the global-illumination setting. */
	ULimenGlobalIlluminationSetting();
	/** Populates the available global-illumination methods. */
	virtual void SetDefaults() override;
	
	/** Returns the global-illumination method currently applied to the scene. */
	EDynamicGlobalIlluminationMethod::Type GetAppliedGlobalIlluminationMethod() const;

protected:
	/** Selection identifier for the Lumen option. */
	UPROPERTY(EditAnywhere, Category="Global Illumination Setting")
	FName LumenEntryId;
	/** Selection identifier for the screen-space option. */
	UPROPERTY(EditAnywhere, Category="Global Illumination Setting")
	FName ScreenSpaceEntryId;
	/** Selection identifier for the disabled option. */
	UPROPERTY(EditAnywhere, Category="Global Illumination Setting")
	FName DisabledEntryId;

private:
	/** Applies the selected global-illumination method during post-process evaluation. */
	void PostProcessSettingEvaluate(FPostProcessSettings& Settings);
};
