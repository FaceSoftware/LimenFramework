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

/** Value setting that applies its level to an Unreal sound class and/or FMOD Studio bus. */
UCLASS(Blueprintable)
class LIMENAUDIOSETTINGS_API ULimenVolumeLevelSetting : public ULimenValueSetting
{
	GENERATED_BODY()

public:
	/** Prefix used to form a full FMOD Studio bus path from a bus name. */
	static inline const FString FmodBusPrefix = TEXT("bus:/");
	
	/** Initializes the setting with a normalized range from zero to one and a default of one. */
	ULimenVolumeLevelSetting();
	/** Hook invoked before the setting data is saved. */
	virtual void PreDataSaved() override;
	/** Hook invoked after the setting data has been loaded. */
	virtual void PostDataLoaded() override;
	/** Resets the FMOD bus reference and resolves the configured bus path when supplied. */
	virtual void SetDefaults() override;
	/** Also requests a re-apply when volume is routed through a Sound Mix, which needs a world. */
	virtual bool ShouldReApplyOnPlayerControllerChange() const override;

protected:
	/** The Sound Class asset used to apply volume level changes. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Volume Level Setting")
	TObjectPtr<USoundClass> SoundClass;
	/** Sound Mix asset associated with this volume setting. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Volume Level Setting")
	TObjectPtr<USoundMix> SoundMix;
	/** @brief The name of the FMOD Studio bus used to construct the full bus path for volume control.
	 * Leave empty if unused.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Volume Level Setting|FMOD")
	FString FmodBusName;
	
	/** Applies the current value to the resolved FMOD bus and configured sound class. */
	virtual void ApplySettingImplementation(const bool bUserRequest) override;

private:
	/** Resolved FMOD Studio bus used when applying the setting. */
	FMOD::Studio::Bus* FmodBus;
};
