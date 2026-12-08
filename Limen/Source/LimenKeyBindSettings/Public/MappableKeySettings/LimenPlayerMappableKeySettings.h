// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "PlayerMappableKeySettings.h"
#include "LimenPlayerMappableKeySettings.generated.h"


/** Describes how an input action is interpreted by the game's key-bind UI. */
UENUM(BlueprintType)
enum class EInputActionHandlingType : uint8
{
	/** No action handling behavior is specified. */
	NotApplicable,
	/** The action is active while its input remains held. */
	Hold,
	/** The action toggles between active and inactive on input. */
	Toggle,
};

/** Editor-configurable metadata and gameplay editability for a player-mappable key. */
UCLASS(Blueprintable, BlueprintType)
class LIMENKEYBINDSETTINGS_API ULimenPlayerMappableKeySettings : public UPlayerMappableKeySettings
{
	GENERATED_BODY()

public:	
	/** User-facing explanation of this key binding. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings")
	FText Description;
	/** Whether players may change this binding in game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings")
	bool bEditableInGame = true;
	/** Whether the binding may override its input action handling type. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings")
	bool bCanOverrideActionHandlingType = false;

	/** Handling behavior configured for the associated input action. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings")
	EInputActionHandlingType InputHandlingType = EInputActionHandlingType::NotApplicable;
};
