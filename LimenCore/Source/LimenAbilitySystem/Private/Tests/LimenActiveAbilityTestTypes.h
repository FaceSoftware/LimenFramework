// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Abilities/LimenActiveAbility.h"
#include "LimenActiveAbilityTestTypes.generated.h"

UCLASS(Transient)
class ULimenTestActiveAbility : public ULimenActiveAbility
{
	GENERATED_BODY()

public:
	void Configure(float Cooldown, float Delay = 0.f, bool bOneShot = false, bool bEnabled = true)
	{
		AbilityCooldown = Cooldown;
		AbilityActivationDelay = Delay;
		bIsOneShot = bOneShot;
		bStartEnabled = bEnabled;
	}

	int32 ActivationCount = 0;
	int32 CancellationCount = 0;

protected:
	virtual void AbilityActivated(AController* Controller, APawn* Pawn) override { ++ActivationCount; }
	virtual void AbilityCancelled(AController* Controller, APawn* Pawn) override { ++CancellationCount; }
};