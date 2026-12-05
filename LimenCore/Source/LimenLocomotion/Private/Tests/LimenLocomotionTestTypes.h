#pragma once

#include "Components/LimenStepAudioComponent.h"
#include "LimenLocomotionTestTypes.generated.h"

UCLASS(Transient)
class ULimenStepAudioTestComponent : public ULimenStepAudioComponent
{
	GENERATED_BODY()

public:
	FVector2D EvaluateSpeed(double Speed) const { return GetStepAudioDelayAndVolumeLevelForVelocity(Speed); }
};