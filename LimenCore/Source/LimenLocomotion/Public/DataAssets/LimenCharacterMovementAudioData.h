// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LimenCharacterMovementAudioData.generated.h"


/**
 * @brief Data asset pairing a physical material with its footstep sound and attenuation.
 * Used by ULimenStepAudioComponent to pick the right step audio for the surface walked on.
 */
UCLASS(Blueprintable)
class LIMENLOCOMOTION_API ULimenCharacterMovementAudioData : public UDataAsset
{
	GENERATED_BODY()

public:
	/** @brief Physical material this entry applies to; matched against ground traces. */
	UPROPERTY(EditAnywhere, Category="Limen")
	TSoftObjectPtr<UPhysicalMaterial> PhysicalMaterial;

	/** @brief Sound played for footsteps on the matching physical material. */
	UPROPERTY(EditAnywhere, Category="Limen")
	TSoftObjectPtr<USoundBase> StepsAudio;
	
	/** @brief Attenuation applied to the step sound; its falloff distance also bounds AI noise events. */
	UPROPERTY(EditAnywhere, Category="Limen")
	TSoftObjectPtr<USoundAttenuation> Attenuation;
};
