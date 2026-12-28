// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LimenCreditsDeveloperSettings.generated.h"


/** @brief A labeled group of credit entries shown in the Limen credits screen. */
USTRUCT(BlueprintType)
struct FCreditSection
{
	GENERATED_BODY()

	/** @brief Heading displayed above the entries in this section. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Section;
	
	/** @brief Credit entries displayed under the section heading. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FText> Credits;
};

	/**
	 * @brief Project settings that provide the sections and entries for the Limen credits screen.
	 */
UCLASS(Config=Limen, DefaultConfig)
class LIMENCREDITS_API ULimenCreditsDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** @brief Returns the configured credit sections from the class default settings object. */
	UFUNCTION(BlueprintCallable)
	static TArray<FCreditSection> GetCredits()
	{
		return GetDefault<ULimenCreditsDeveloperSettings>()->CreditsSections;
	}

	/** @brief Credit sections configured for the project. */
	UPROPERTY(EditAnywhere, Config)
	TArray<FCreditSection> CreditsSections;

	/** @brief Places these settings in the Project settings container. */
	virtual FName GetContainerName() const override { return TEXT("Project"); }
	/** @brief Places these settings in the Game category. */
	virtual FName GetCategoryName() const override { return TEXT("Game"); }
	/** @brief Returns the settings section identifier shown in the editor. */
	virtual FName GetSectionName() const override { return TEXT("Limen Credits"); }

#if WITH_EDITOR
	/** @brief Returns the localized display title for the settings section. */
	virtual FText GetSectionText() const { return FText::FromString(TEXT("Limen Credits")); }
#endif

protected:

private:
};
