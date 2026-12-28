// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenDynamicAudioRangeCompressionSetting.generated.h"

/** Selection setting that applies the chosen dynamic audio range through an FMOD global parameter. */
UCLASS()
class LIMENAUDIOSETTINGS_API ULimenDynamicAudioRangeCompressionSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()
	
public:
	/** Defines Normal and Night Mode choices and the FMOD parameter used to apply them. */
	ULimenDynamicAudioRangeCompressionSetting();
	
protected:
	/** Name of the FMOD global parameter receiving the selected numeric value. */
	UPROPERTY(EditAnywhere, Category="Dynamic Range Compression")
	FName FMODParameter;
	
	/** Selection identifier representing the normal-range option. */
	UPROPERTY(EditAnywhere, Category="Dynamic Range Compression")
	FName NormalOptionDisplayId;
	/** Selection identifier representing the low-range (Night Mode) option. */
	UPROPERTY(EditAnywhere, Category="Dynamic Range Compression")
	FName LowOptionDisplayId;
	
	/** Applies the current selection to the FMOD parameter when the runtime system is available. */
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
	
private:
};
