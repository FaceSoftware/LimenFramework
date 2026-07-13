// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenDynamicAudioRangeCompressionSetting.generated.h"

/**
 * 
 */
UCLASS()
class LIMENAUDIOSETTINGS_API ULimenDynamicAudioRangeCompressionSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()
	
public:
	ULimenDynamicAudioRangeCompressionSetting();
	
protected:
	UPROPERTY(EditAnywhere, Category="Dynamic Range Compression")
	FName FMODParameter;
	
	UPROPERTY(EditAnywhere, Category="Dynamic Range Compression")
	FName NormalOptionDisplayId;
	UPROPERTY(EditAnywhere, Category="Dynamic Range Compression")
	FName LowOptionDisplayId;
	
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
	
private:
};
