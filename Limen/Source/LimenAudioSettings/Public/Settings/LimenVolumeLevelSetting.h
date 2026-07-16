// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenValueSetting.h"
#include "LimenVolumeLevelSetting.generated.h"

class USoundMix;

namespace FMOD::Studio
{
	class Bus;
}

class USoundClass;

/**
 * 
 */
UCLASS(Blueprintable)
class LIMENAUDIOSETTINGS_API ULimenVolumeLevelSetting : public ULimenValueSetting
{
	GENERATED_BODY()

public:
	static inline const FString FmodBusPrefix = TEXT("bus:/");
	
	ULimenVolumeLevelSetting();
	virtual void PreDataSaved() override;
	virtual void PostDataLoaded() override;
	virtual void SetDefaults() override;

protected:
	/** The Sound Class asset used to apply volume level changes. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Volume Level Setting")
	TObjectPtr<USoundClass> SoundClass;
	/** @brief The Sound Mix asset used to apply volume level changes. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Volume Level Setting")
	TObjectPtr<USoundMix> SoundMix;
	/** @brief The name of the FMOD Studio bus used to construct the full bus path for volume control.
	 * Leave empty if unused.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Volume Level Setting|FMOD")
	FString FmodBusName;
	
	virtual void ApplySettingImplementation(const bool bUserRequest) override;

private:
	FMOD::Studio::Bus* FmodBus;
};
