// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LimenSocialLinkSettings.generated.h"


/** @brief Configurable social link with optional icon and display text. */
USTRUCT(BlueprintType)
struct LIMENSOCIALLINKINTEGRATION_API FSocialLink
{
	GENERATED_BODY()
	
public:
	/** @brief Initializes a social link with its default values. */
	FSocialLink();
	
	/** @brief Stable identifier used to look up this link. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Id;
	/** @brief Optional image displayed with the link. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UTexture2D> Image;
	/** @brief Text displayed for the link. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Text;
	/** @brief Destination URL for the link. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Hyperlink;
};

/** @brief Project-configured collection of social links. */
UCLASS(Config="Limen", DefaultConfig)
class LIMENSOCIALLINKINTEGRATION_API ULimenSocialLinkSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** @brief Social links configured for the project. */
	UPROPERTY(EditAnywhere, Config)
	TArray<FSocialLink> SocialLinks;

	/** @brief Finds the configured link with the specified identifier. */
	UFUNCTION(BlueprintCallable)
	static bool GetSocialLink(const FName& Id, FSocialLink& OutLink);
	/** @brief Returns all configured social links. */
	UFUNCTION(BlueprintCallable)
	static const TArray<FSocialLink>& GetSocialLinks();
	
	/** @brief Returns the settings container name. */
	virtual FName GetContainerName() const override;
	/** @brief Returns the settings category name. */
	virtual FName GetCategoryName() const override;
	/** @brief Returns the settings section name. */
	virtual FName GetSectionName() const override;

#if WITH_EDITOR
	/** @brief Returns the localized editor label for this settings section. */
	virtual FText GetSectionText() const override;
	/** @brief Returns the localized editor description for this settings section. */
	virtual FText GetSectionDescription() const override;
#endif

};
