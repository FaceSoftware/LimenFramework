// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LimenModalsDeveloperSettings.generated.h"

class ULimenGenericModalWidget;
/** Project configuration selecting the widget classes used for each modal type. */
UCLASS(Config="Limen")
class LIMENMODALS_API ULimenModalsDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Widget class used to display confirmation dialogs. */
	UPROPERTY(EditAnywhere, Config, Category="Limen|Modals")
	TSoftClassPtr<ULimenGenericModalWidget> ConfirmationModalClass;
	
	/** Widget class used to display consent dialogs. */
	UPROPERTY(EditAnywhere, Config, Category="Limen|Modals")
	TSoftClassPtr<ULimenGenericModalWidget> ConsentModalClass;
	
	/** Widget class used to display timed dialogs. */
	UPROPERTY(EditAnywhere, Config, Category="Limen|Modals")
	TSoftClassPtr<ULimenGenericModalWidget> TimedModalClass;

	/** Initializes the settings section name shown in project settings. */
	ULimenModalsDeveloperSettings()
	{
		SectionName = TEXT("Limen - Modals System");
	}
};
