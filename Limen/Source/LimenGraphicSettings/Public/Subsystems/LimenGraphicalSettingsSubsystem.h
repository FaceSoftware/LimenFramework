// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/PostProcessVolume.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"
#include "LimenGraphicalSettingsSubsystem.generated.h"

class ULimenGraphicalSettingsCameraModifier;
class ULimenGraphicalSettingsSubsystem;
class ULimenGraphicalSettingsDeveloperSettings;


/** Subsystem that owns and coordinates the modular graphical settings. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenGraphicalSettingsSubsystem : public ULimenModularSettingsSubsystem
{
	GENERATED_BODY()


public:
	/** Broadcasts the post-process settings so listeners can contribute changes. */
	DECLARE_MULTICAST_DELEGATE_OneParam(FPostProcessSettingsDelegate, FPostProcessSettings& /* OutSettings */);
	FPostProcessSettingsDelegate OnPostProcessSettingEvaluate;
	/** Broadcasts when the associated player controller changes. */
	DECLARE_MULTICAST_DELEGATE_OneParam(FPlayerControllerChanged, APlayerController* /* PlayerController */);
	FPlayerControllerChanged OnPlayerControllerChanged;
	
	/** Creates the graphical settings subsystem. */
	ULimenGraphicalSettingsSubsystem();
	/** Determines whether this subsystem should be created for the supplied outer. */
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	/** Updates the subsystem's player-controller association. */
	virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;
#if WITH_EDITOR
	/** Returns whether settings are persisted while running in the editor. */
	virtual bool UseStorageInEditor() const override;
#endif
	
	/** Returns the camera modifier used to apply graphical settings. */
	ULimenGraphicalSettingsCameraModifier* GetCameraModifier() const;

protected:
	/** Loads the default graphical setting objects. */
	virtual void LoadDefaultSettingsList() override;

private:
	/** Developer configuration used to select subsystem behavior and camera modifier. */
	TWeakObjectPtr<const ULimenGraphicalSettingsDeveloperSettings> SubsystemSettings;
	/** Camera modifier that applies this subsystem's graphical setting contributions. */
	TWeakObjectPtr<ULimenGraphicalSettingsCameraModifier> CameraModifier;
};
