// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/LimenGlobalRandomStreamSubsystem.h"
#include "LimenLoadingScreenSettings.generated.h"

class ULimenLoadingScreenLiaison;
class ULimenLoadingScreenParameters;
/**
 * 
 */
UCLASS(Config="Limen")
class LIMENLEVELTRANSITIONS_API ULimenLoadingScreenSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:	
	UPROPERTY(EditAnywhere, Config)
	TSoftClassPtr<ULimenLoadingScreenLiaison> LoadingScreenLiaison = ULimenMoviePlayerLoadingScreenLiaison::StaticClass();
	UPROPERTY(EditAnywhere, Config)
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>> LoadingScreens;
	UPROPERTY(EditAnywhere, Config)
	TSoftObjectPtr<ULimenLoadingScreenParameters> DefaultLoadingScreen;

#if WITH_EDITORONLY_DATA
	
	UPROPERTY(EditAnywhere, Config)
	bool bDisplayLoadingScreenInEditor;
	
#endif

	ULimenLoadingScreenSettings()
	{
		CategoryName = TEXT("Game");
		SectionName = TEXT("Limen - Loading Screens");
#if WITH_EDITOR
		bDisplayLoadingScreenInEditor = true;
#endif
	}

#if WITH_EDITOR
	virtual FText GetSectionText() const override
	{
		return FText::FromName(SectionName);
	}
	
	virtual FText GetSectionDescription() const override
	{
		return FText::FromString(TEXT("Configure loading screens when loading specific maps"));
	}
#endif
};
