#pragma once

#include "Components/LimenStepAudioComponent.h"
#include "LimenLocomotionTestTypes.generated.h"

/**
 * @brief Step audio component exposing the protected velocity interpolation for tests.
 */
UCLASS(Transient)
class ULimenStepAudioTestComponent : public ULimenStepAudioComponent
{
	GENERATED_BODY()

public:
	/** @brief Evaluates the step delay/volume curve for a speed and returns it. */
	FVector2D EvaluateSpeed(double Speed) const { return GetStepAudioDelayAndVolumeLevelForVelocity(Speed); }
};