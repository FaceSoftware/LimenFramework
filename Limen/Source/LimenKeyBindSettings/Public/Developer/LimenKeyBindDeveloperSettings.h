// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Developer/LimenModularSettingsSubsystemDeveloperSettings.h"
#include "MappableKeySettings/LimenPlayerMappableKeySettings.h"
#include "LimenKeyBindDeveloperSettings.generated.h"


enum class EInputActionHandlingType : uint8;
class UInputTrigger;
class UInputAction;
class UInputMappingContext;

/** Developer configuration for key-binding mapping contexts and settings. */
UCLASS(Config="Limen")
class LIMENKEYBINDSETTINGS_API ULimenKeyBindDeveloperSettings : public ULimenModularSettingsSubsystemDeveloperSettings
{
	GENERATED_BODY()
	
	using FMappingContextSoftPtr = TSoftObjectPtr<UInputMappingContext>;
	using FPawnClassSoftPtr = TSoftClassPtr<APawn>;
	using FPlayerControllerClassSoftPtr = TSoftClassPtr<APlayerController>;

public:
	/** Mapping contexts selected for player-controller classes. */
	UPROPERTY(EditDefaultsOnly, Config)
	TMap<TSoftClassPtr<APlayerController>, TSoftObjectPtr<UInputMappingContext>> PlayerMappingContexts;
	/** Mapping contexts selected for pawn classes. */
	UPROPERTY(EditDefaultsOnly, Config)
	TMap<TSoftClassPtr<APawn>, TSoftObjectPtr<UInputMappingContext>> PawnMappingContexts;
	
	
	/** Initializes the settings section label. */
	ULimenKeyBindDeveloperSettings()
	{
		SectionName = TEXT("Limen - Key Bind Settings");
	}

	/** Returns all configured player and pawn mapping contexts. */
	TArray<FMappingContextSoftPtr> GetAllInputMappingContexts() const;
};
