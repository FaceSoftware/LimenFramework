// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"
#include "LimenGameSettingsSubsystem.generated.h"


class ULimenGameSettingsDeveloperSettings;

/**
 * 
 */
UCLASS()
class LIMENGAMESETTINGS_API ULimenGameSettingsSubsystem : public ULimenModularSettingsSubsystem
{
	GENERATED_BODY()

public:
	ULimenGameSettingsSubsystem();
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
#if WITH_EDITOR
	virtual bool UseStorageInEditor() const override;
#endif
	
protected:
	virtual void LoadDefaultSettingsList() override;

private:
	UPROPERTY()
	TObjectPtr<const ULimenGameSettingsDeveloperSettings> SubsystemSettings;
};
