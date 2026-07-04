// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenValueSetting.h"
#include "LimenSensitivitySetting.generated.h"


class UInputAction;
class ULimenKeyBindSubsystem;

/**
 * 
 */
UCLASS()
class LIMENKEYBINDSETTINGS_API ULimenSensitivitySetting : public ULimenValueSetting
{
	GENERATED_BODY()

public:
	ULimenSensitivitySetting();
	virtual void SetDefaults() override;
	virtual bool ShouldReApplyOnPawnChange() const override;
	
protected:
	UPROPERTY(EditAnywhere, Category="Sensitivity Setting")
	TObjectPtr<const UInputAction> BoundInputAction;
	UPROPERTY(EditAnywhere, Category="Sensitivity Setting")
	bool bInputActionBoundToPlayerController;
	
	virtual void ApplySettingImplementation(bool bUserRequest = false) override;
	
private:
	TWeakObjectPtr<ULimenKeyBindSubsystem> KeybindSubsystem;
};
