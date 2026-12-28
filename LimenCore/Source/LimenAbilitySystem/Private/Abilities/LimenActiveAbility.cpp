// Copyright Face Software. All Rights Reserved.


#include "Abilities/LimenActiveAbility.h"

#include "TimerManager.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"


ULimenActiveAbility::ULimenActiveAbility() : Super()
{
	AbilityCooldown = 0.f;
	bIsCooldownOver = true;
	bIsActive = false;
	AbilityActivationDelay = 0.f;
	bIsOneShot = false;
	bStartEnabled = true;
	bIsEnabled = true;
}

void ULimenActiveAbility::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bIsActive,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
}

void ULimenActiveAbility::Initialize(AActor* InOwner)
{
	if (IsInitialized())
	{
		Deinitialize(GetOwner());
	}

	Super::Initialize(InOwner);
	SetActiveState(false);
	bIsEnabled = bStartEnabled;
	bIsCooldownOver = true;
}

void ULimenActiveAbility::Deinitialize(AActor* InOwner)
{
	if (IsInitialized() && GetOwner() && GetOwner()->HasAuthority())
	{
		ForceDeactivateAbility();
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AbilityTimerHandle);
		World->GetTimerManager().ClearTimer(AbilityCooldownTimer);
	}
	SetActiveState(false);
	bIsEnabled = false;
	bIsCooldownOver = true;
	Super::Deinitialize(InOwner);
}

void ULimenActiveAbility::ForceDeactivateAbility()
{
	if (!IsInitialized() || !IsActive()) return;
	Super::ForceDeactivateAbility();

	if (!GetOwner() || !GetWorld()) return;
	check(GetOwner()->HasAuthority())
	PerformDeactivation(nullptr, nullptr);
}

void ULimenActiveAbility::Enable()
{
	bIsEnabled = true;
}

void ULimenActiveAbility::Disable()
{
	bIsEnabled = false;
	ForceDeactivateAbility();
}

void ULimenActiveAbility::ActivateAbility(AController* Controller, APawn* Pawn)
{
	if (!IsInitialized() || !GetOwner() || !GetWorld()) return;
	check(GetOwner()->HasAuthority())
	if (!CanActivateAbility()) return;
	
	SetActiveState(true);
	if (FMath::IsNearlyZero(AbilityActivationDelay) || FMath::IsNegativeOrNegativeZero(AbilityActivationDelay))
	{
		AbilityActivated_Wrapper(Controller, Pawn);
	}
	else
	{
		const TWeakObjectPtr<AController> WeakController = Controller;
		const TWeakObjectPtr<APawn> WeakPawn = Pawn;
		GetWorld()->GetTimerManager().SetTimer(AbilityTimerHandle, FTimerDelegate::CreateWeakLambda(this, [this, WeakController, WeakPawn]
		{
			AbilityActivated_Wrapper(WeakController.Get(), WeakPawn.Get());
		})
		, AbilityActivationDelay, false);
	}
}

void ULimenActiveAbility::DeactivateAbility(AController* Controller, APawn* Pawn)
{
	if (!IsInitialized() || !GetOwner() || !GetWorld()) return;
	check(GetOwner()->HasAuthority())
	if (!CanDeactivateAbility()) return;

	PerformDeactivation(Controller, Pawn);
}

void ULimenActiveAbility::PerformDeactivation(AController* Controller, APawn* Pawn)
{
	SetActiveState(false);
	GetWorld()->GetTimerManager().ClearTimer(AbilityTimerHandle);
	StartCooldownTimer();
	AbilityCancelled(Controller, Pawn);

	Multicast_AbilityDeactivated(Controller, Pawn);
}

bool ULimenActiveAbility::CanActivateAbility() const
{
	return IsInitialized() && GetOwner() && GetWorld() && IsEnabled() && !IsOnCooldown() && !IsActive();
}

bool ULimenActiveAbility::CanDeactivateAbility() const
{
	return IsActive() && IsInitialized();
}

float ULimenActiveAbility::GetFullCooldownTime() const
{
	return AbilityCooldown;
}

float ULimenActiveAbility::GetRemainingCooldownTime() const
{
	if (bIsCooldownOver) return 0.f;

	const UWorld* World = GetWorld();
	return World ? FMath::Max(0.f, World->GetTimerManager().GetTimerRemaining(AbilityCooldownTimer)) : 0.f;
}

bool ULimenActiveAbility::IsActive() const
{
	return bIsActive;
}

bool ULimenActiveAbility::IsEnabled() const
{
	return bIsEnabled;
}

bool ULimenActiveAbility::IsOnCooldown() const
{
	return !bIsCooldownOver;
}

void ULimenActiveAbility::SetCooldownOver()
{
	if (!bIsCooldownOver) bIsCooldownOver = true;
}

void ULimenActiveAbility::AbilityActivated(AController* Controller, APawn* Pawn)
{
}

void ULimenActiveAbility::AbilityCancelled(AController* Controller, APawn* Pawn)
{
}

void ULimenActiveAbility::AbilityActivated_Wrapper(AController* Controller, APawn* Pawn)
{
	if (!IsInitialized() || !IsActive()) return;

	SetActiveState(!bIsOneShot);
	if (bIsOneShot)
	{
		StartCooldownTimer();
	}
	AbilityActivated(Controller, Pawn);
	if (!IsInitialized()) return;
	BP_OnAbilityActivated(Controller, Pawn);
	if (!IsInitialized()) return;

	Multicast_AbilityActivated(Controller, Pawn);
}

void ULimenActiveAbility::SetActiveState(const bool bNewIsActive)
{
	bIsActive = bNewIsActive;
	MARK_PROPERTY_DIRTY_FROM_NAME(ULimenActiveAbility, bIsActive, this);
}

void ULimenActiveAbility::StartCooldownTimer()
{
	if (FMath::IsNearlyZero(AbilityCooldown) || AbilityCooldown < 0.f)
	{
		SetCooldownOver();
		return;
	}
	
	bIsCooldownOver = false;
	GetWorld()->GetTimerManager().SetTimer(AbilityCooldownTimer, this, &ThisClass::SetCooldownOver, AbilityCooldown, false);
}

void ULimenActiveAbility::Multicast_AbilityActivated_Implementation(AController* Controller, APawn* Pawn)
{
	OnAbilityActivated.Broadcast(this);
}

void ULimenActiveAbility::Multicast_AbilityDeactivated_Implementation(AController* Controller, APawn* Pawn)
{
	OnAbilityDeactivated.Broadcast(this);
}
