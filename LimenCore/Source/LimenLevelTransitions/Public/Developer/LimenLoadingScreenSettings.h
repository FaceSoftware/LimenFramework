// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Objects/LimenLoadingScreenLiaison.h"
#include "Subsystems/LimenGlobalRandomStreamSubsystem.h"
#include "LimenLoadingScreenSettings.generated.h"

class ULimenLoadingScreenParameters;
/**
 * @brief Project settings configuring the loading screen system.
 * Selects the liaison backend class and maps worlds to their loading screen parameters.
 */
UCLASS(Config="Limen")
class LIMENLEVELTRANSITIONS_API ULimenLoadingScreenSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:	
	/** @brief Liaison backend class that drives loading screens; defaults to the movie player implementation. */
	UPROPERTY(EditAnywhere, Config)
	TSoftClassPtr<ULimenLoadingScreenLiaison> LoadingScreenLiaison = ULimenMoviePlayerLoadingScreenLiaison::StaticClass();
	/** @brief Per-world loading screen parameters; worlds not listed use DefaultLoadingScreen. */
	UPROPERTY(EditAnywhere, Config)
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>> LoadingScreens;
	/** @brief Fallback loading screen parameters used when a world has no specific entry. */
	UPROPERTY(EditAnywhere, Config)
	TSoftObjectPtr<ULimenLoadingScreenParameters> DefaultLoadingScreen;

#if WITH_EDITORONLY_DATA
	
	/** @brief Whether the transition subsystem (and loading screens) should be created in the editor. */
	UPROPERTY(EditAnywhere, Config)
	bool bDisplayLoadingScreenInEditor;
	
#endif

	/** @brief Sets the settings category and defaults. */
	ULimenLoadingScreenSettings()
	{
		CategoryName = TEXT("Game");
		SectionName = TEXT("Limen - Loading Screens");
#if WITH_EDITOR
		bDisplayLoadingScreenInEditor = true;
#endif
	}

#if WITH_EDITOR
	/** @brief Returns the section display text for the settings UI. */
	virtual FText GetSectionText() const override
	{
		return FText::FromName(SectionName);
	}
	
	/** @brief Returns the section description shown in the settings UI. */
	virtual FText GetSectionDescription() const override
	{
		return FText::FromString(TEXT("Configure loading screens when loading specific maps"));
	}
#endif
};

