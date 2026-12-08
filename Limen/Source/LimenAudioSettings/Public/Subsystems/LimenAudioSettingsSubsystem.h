// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"
#include "LimenAudioSettingsSubsystem.generated.h"

class ULimenAudioDeveloperSettings;
/** Modular settings subsystem that loads configured audio settings. */
UCLASS()
class LIMENAUDIOSETTINGS_API ULimenAudioSettingsSubsystem : public ULimenModularSettingsSubsystem
{
	GENERATED_BODY()

public:
	/** Initializes the save-data name used by this subsystem. */
	ULimenAudioSettingsSubsystem();
	/** Creates this subsystem only when enabled in audio developer settings. */
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	
#if WITH_EDITOR
	/** Returns whether settings are persisted in the editor, based on developer settings. */
	virtual bool UseStorageInEditor() const override;
#endif

protected:
	/** Instantiates and registers the setting classes configured in developer settings. */
	virtual void LoadDefaultSettingsList() override;

private:
	/** Developer settings object supplying the configured audio setting classes. */
	TWeakObjectPtr<const ULimenAudioDeveloperSettings> SubsystemSettings;
};
