// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenBlendableSetting.generated.h"

struct FPostProcessSettings;
class APostProcessVolume;


/** Toggles a post-process blendable asset in the active camera's settings. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenBlendableSetting : public ULimenToggleSetting
{
	GENERATED_BODY()

public:
	/** Creates the blendable setting. */
	ULimenBlendableSetting();
	/** Initializes the setting's default toggle state. */
	virtual void SetDefaults() override;
	/** Returns whether this setting must be reapplied when the player controller changes. */
	virtual bool ShouldReApplyOnPlayerControllerChange() const override;

protected:
	/** 
	 * @brief The asset implementing the Blendable Interface used to apply the post-process effect based on the current
	 * toggle state. 
	 */
	UPROPERTY(EditAnywhere, Category="Blendable Setting", meta=(AllowedClasses="/Script/Engine.BlendableInterface"))
	TObjectPtr<UObject> BlendableAsset;
	
	/** Adds or removes the blendable asset according to the current setting value. */
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
	
	
private:
	/** Adds this setting's blendable contribution to post-process evaluation. */
	void PostProcessSettingEvaluate(FPostProcessSettings& Settings);
};
