// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LimenModularSettingsSubsystemDeveloperSettings.generated.h"


class ULimenSetting;

/**
 * Base class for developer settings for a modular settings subsystem.
 * Used to add settings to a specific subsystem
 */
UCLASS(Config="Limen", Abstract)
class LIMENMODULARSETTINGS_API ULimenModularSettingsSubsystemDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Whether the subsystem loads settings from this developer-settings configuration. */
	UPROPERTY(EditAnywhere, Config, Category="Settings")
	bool bUseSubsystem = false;
	/** Setting classes to instantiate and manage in the subsystem. */
	UPROPERTY(EditAnywhere, Config, Category="Settings")
	TArray<TSoftClassPtr<ULimenSetting>> SettingsList;
#if WITH_EDITORONLY_DATA
	/** Whether the subsystem may use persistent saves while running in the editor. */
	UPROPERTY(EditAnywhere, Config, Category="Settings")
	bool bEnableSavesInEditor = false;
#endif
	
	/** Initializes the project settings category and section names. */
	ULimenModularSettingsSubsystemDeveloperSettings()
	{
		CategoryName = TEXT("Game");
		SectionName = TEXT("Modular Settings");	
	}

	/** Places this settings section in Project Settings. */
	virtual FName GetContainerName() const override
	{
		return TEXT("Project");
	}

#if WITH_EDITOR

	/** Returns the localized section title displayed in the editor. */
	virtual FText GetSectionText() const override
	{
		return FText::FromName(SectionName);
	}
	
#endif
};
