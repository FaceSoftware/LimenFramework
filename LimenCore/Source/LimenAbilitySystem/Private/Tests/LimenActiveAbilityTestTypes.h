// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Abilities/LimenActiveAbility.h"
#include "LimenActiveAbilityTestTypes.generated.h"

/** Active-ability fixture exposing configuration and lifecycle call counts to tests. */
UCLASS(Transient)
class ULimenTestActiveAbility : public ULimenActiveAbility
{
	GENERATED_BODY()

public:
	/** Sets the ability's timing and activation options for a test. */
	void Configure(float Cooldown, float Delay = 0.f, bool bOneShot = false, bool bEnabled = true)
	{
		AbilityCooldown = Cooldown;
		AbilityActivationDelay = Delay;
		bIsOneShot = bOneShot;
		bStartEnabled = bEnabled;
	}

	/** Number of times the activation hook has run. */
	int32 ActivationCount = 0;
	/** Number of times the cancellation hook has run. */
	int32 CancellationCount = 0;

protected:
	/** Counts activation-hook calls for assertions. */
	virtual void AbilityActivated(AController* Controller, APawn* Pawn) override { ++ActivationCount; }
	/** Counts cancellation-hook calls for assertions. */
	virtual void AbilityCancelled(AController* Controller, APawn* Pawn) override { ++CancellationCount; }
};