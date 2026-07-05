// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"
#include "LimenAudioSettingsSubsystem.generated.h"

class ULimenAudioDeveloperSettings;
/**
 * 
 */
UCLASS()
class LIMENAUDIOSETTINGS_API ULimenAudioSettingsSubsystem : public ULimenModularSettingsSubsystem
{
	GENERATED_BODY()

public:
	ULimenAudioSettingsSubsystem();
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	
#if WITH_EDITOR
	virtual bool UseStorageInEditor() const override;
#endif

protected:
	virtual void LoadDefaultSettingsList() override;

private:
	TWeakObjectPtr<const ULimenAudioDeveloperSettings> SubsystemSettings;
};
