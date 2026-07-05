// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/PostProcessVolume.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"
#include "LimenGraphicalSettingsSubsystem.generated.h"

class ULimenGraphicalSettingsCameraModifier;
class ULimenGraphicalSettingsSubsystem;
class ULimenGraphicalSettingsDeveloperSettings;


/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenGraphicalSettingsSubsystem : public ULimenModularSettingsSubsystem
{
	GENERATED_BODY()


public:
	DECLARE_MULTICAST_DELEGATE_OneParam(FPostProcessSettingsDelegate, FPostProcessSettings& /* OutSettings */);
	FPostProcessSettingsDelegate OnPostProcessSettingEvaluate;
	DECLARE_MULTICAST_DELEGATE_OneParam(FPlayerControllerChanged, APlayerController* /* PlayerController */);
	FPlayerControllerChanged OnPlayerControllerChanged;
	
	ULimenGraphicalSettingsSubsystem();
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;
#if WITH_EDITOR
	virtual bool UseStorageInEditor() const override;
#endif
	
	ULimenGraphicalSettingsCameraModifier* GetCameraModifier() const;

protected:
	virtual void LoadDefaultSettingsList() override;

private:
	TWeakObjectPtr<const ULimenGraphicalSettingsDeveloperSettings> SubsystemSettings;
	TWeakObjectPtr<ULimenGraphicalSettingsCameraModifier> CameraModifier;
};
