// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"
#include "LimenGameSettingsSubsystem.generated.h"


class ULimenGameSettingsDeveloperSettings;

/** Game-specific modular settings subsystem, configured through developer settings. */
UCLASS()
class LIMENGAMESETTINGS_API ULimenGameSettingsSubsystem : public ULimenModularSettingsSubsystem
{
	GENERATED_BODY()

public:
	/** Constructs the subsystem and assigns its settings save-data name. */
	ULimenGameSettingsSubsystem();
	/** Determines whether developer configuration enables this subsystem. */
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
#if WITH_EDITOR
	/** Returns whether settings persistence is enabled in the editor. */
	virtual bool UseStorageInEditor() const override;
#endif
	
protected:
	/** Loads and initializes the setting classes configured for this subsystem. */
	virtual void LoadDefaultSettingsList() override;

private:
	/** Developer settings supplying the configured settings list and subsystem options. */
	UPROPERTY()
	TObjectPtr<const ULimenGameSettingsDeveloperSettings> SubsystemSettings;
};
