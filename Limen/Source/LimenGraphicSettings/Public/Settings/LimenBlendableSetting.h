// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenBlendableSetting.generated.h"

struct FPostProcessSettings;
class APostProcessVolume;


/**
 *
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenBlendableSetting : public ULimenToggleSetting
{
	GENERATED_BODY()

public:	
	ULimenBlendableSetting();
	virtual void SetDefaults() override;
	virtual bool ShouldReApplyOnPlayerControllerChange() const override;

protected:
	/** 
	 * @brief The asset implementing the Blendable Interface used to apply the post-process effect based on the current
	 * toggle state. 
	 */
	UPROPERTY(EditAnywhere, Category="Blendable Setting", meta=(AllowedClasses="/Script/Engine.BlendableInterface"))
	TObjectPtr<UObject> BlendableAsset;
	
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
	
	
private:
	void PostProcessSettingEvaluate(FPostProcessSettings& Settings);
};
