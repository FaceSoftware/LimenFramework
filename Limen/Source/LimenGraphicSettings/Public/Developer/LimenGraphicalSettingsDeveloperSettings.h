// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CameraModifiers/LimenGraphicalSettingsCameraModifier.h"
#include "Developer/LimenModularSettingsSubsystemDeveloperSettings.h"
#include "LimenGraphicalSettingsDeveloperSettings.generated.h"


/** Project configuration for the graphical-settings subsystem. */
UCLASS(Config="Limen")
class LIMENGRAPHICSETTINGS_API ULimenGraphicalSettingsDeveloperSettings : public ULimenModularSettingsSubsystemDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Camera modifier class instantiated to apply graphical post-process settings. */
	UPROPERTY(EditAnywhere, Config, Category="Graphical Settings")
	TSoftClassPtr<ULimenGraphicalSettingsCameraModifier> CameraModifierClass;
	
	
	/** Sets the configuration section label and default camera modifier class. */
	ULimenGraphicalSettingsDeveloperSettings()
	{
		SectionName = TEXT("Limen - Graphic Settings");
		CameraModifierClass = ULimenGraphicalSettingsCameraModifier::StaticClass();
	}
};
