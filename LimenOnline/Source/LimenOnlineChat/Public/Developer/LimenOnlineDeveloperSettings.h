// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Templates/SubclassOf.h"
#include "LimenOnlineDeveloperSettings.generated.h"

class ULimenChatBox;
/** @brief Project settings for the Limen Online chat integration. */
UCLASS(Config=Limen)
class LIMENONLINECHAT_API ULimenOnlineDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** @brief Creates the settings object with the default developer-settings configuration. */
	ULimenOnlineDeveloperSettings() = default;
	
	/** @brief Encryption key identifier used by chat message encryption. */
	UPROPERTY(EditAnywhere, Config)
	FGuid ChatEncryptionKey;
	
	
	/** @brief Gets the settings container name. @return Project container name. */
	virtual FName GetContainerName() const override
	{
		return TEXT("Project");
	}
	/** @brief Gets the settings category name. @return Project category name. */
	virtual FName GetCategoryName() const override
	{
		return TEXT("Project");
	}
	/** @brief Gets the settings section name. @return Limen Online section name. */
	virtual FName GetSectionName() const override
	{
		return TEXT("Limen Online");
	}

#if WITH_EDITOR
	
	/** @brief Gets the localized settings section title. @return Section title. */
	virtual FText GetSectionText() const override
	{
		return FText::FromString(TEXT("Limen Online"));
	}
	/** @brief Gets the settings section description. @return Section description. */
	virtual FText GetSectionDescription() const override
	{
		return FText::FromString(TEXT("Limen Online settings"));
	}
	
#endif
};
