// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LimenSaveSystemDeveloperSettings.generated.h"

class ULimenSaveWidget;
/** @brief Project settings for configuring save-system presentation. */
UCLASS(Config="Limen")
class LIMENSAVESYSTEM_API ULimenSaveSystemDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** @brief Creates settings and assigns its editor category and section. */
	ULimenSaveSystemDeveloperSettings()
	{
		CategoryName = TEXT("Game");
		SectionName = TEXT("Limen - Save System");
	}
	
	/** @brief Widget class used to display save/load progress. */
	UPROPERTY(EditAnywhere, Config)
	TSubclassOf<ULimenSaveWidget> SaveWidgetClass;
};
