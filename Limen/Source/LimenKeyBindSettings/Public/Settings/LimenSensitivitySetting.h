// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenValueSetting.h"
#include "LimenSensitivitySetting.generated.h"


class UInputAction;
class ULimenKeyBindSubsystem;

/** Scales the value of a configured Enhanced Input action. */
UCLASS()
class LIMENKEYBINDSETTINGS_API ULimenSensitivitySetting : public ULimenValueSetting
{
	GENERATED_BODY()

public:
	/** Creates the sensitivity setting. */
	ULimenSensitivitySetting();
	/** Initializes the setting's default value. */
	virtual void SetDefaults() override;
	/** Returns whether the value should be reapplied when the pawn changes. */
	virtual bool ShouldReApplyOnPawnChange() const override;
	
protected:
	/** Input action whose scalar value is controlled by this setting. */
	UPROPERTY(EditAnywhere, Category="Sensitivity Setting")
	TObjectPtr<const UInputAction> BoundInputAction;
	/** Whether the action mapping is resolved from the player controller rather than the pawn. */
	UPROPERTY(EditAnywhere, Category="Sensitivity Setting")
	bool bInputActionBoundToPlayerController;
	
	/** Applies the configured sensitivity to the bound input action. */
	virtual void ApplySettingImplementation(bool bUserRequest = false) override;
	
private:
	/** Key-bind subsystem used to resolve the mapping context for the action. */
	TWeakObjectPtr<ULimenKeyBindSubsystem> KeybindSubsystem;
};
