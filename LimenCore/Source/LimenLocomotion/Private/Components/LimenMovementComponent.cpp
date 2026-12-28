// Copyright Face Software. All Rights Reserved.


/**
 * @file
 * Limen character movement implementation: sprint/slow walk modifiers, custom air strafing
 * physics, crouch jumping and optional surfing on top of UCharacterMovementComponent.
 */

#include "Components/LimenMovementComponent.h"

#include "BlueprintLibraries/LimenCoreStatics.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Serialization/MemoryReader.h"


/** @brief Initializes movement speeds and the default air-strafing, jumping and surfing options. */
ULimenMovementComponent::ULimenMovementComponent(const FObjectInitializer& InObjectInitializer)
	: Super(InObjectInitializer)
{	
	SlowWalkSpeed = 100.f;
	MaxWalkSpeed = 400.f;
	SprintSpeed = 800.f;
	bSprintingEnabledByDefault = false;

	CrouchSlowWalkSpeed = 50.f;
	MaxWalkSpeedCrouched = 200.f;
	CrouchSprintSpeed = 400.f;
	bSlowWalkEnabledByDefault = false;

	bSprintingEnabledByDefault = false;
	WalkMode = EWalkModifier::None;
	bEnableAirStrafing = true;
	AirAcceleration = 10.f;
	MaxAirStrafeSpeed = 30.f;
	bAllowJumpingWhileCrouched = true;
	bLogCurrentSpeed = false;
	bEnableSurfing = false;

	ReplicatedWalkMode = static_cast<uint8>(EWalkModifier::None);
	MaxWalkSpeed_Cached = 0.f;
	MaxWalkSpeedCrouched_Cached = 0.f;
	AirControl_Original = 0.f;
	AirControlBoostMultiplier_Original = 0.f;
	AirControlBoostVelocityThreshold_Original = 0.f;
	BrakingDecelerationFalling_Original = 0.f;
	bAirStrafingOverrideApplied = false;

	SetIsReplicatedByDefault(true);
}

/** @brief Registers the replicated air-strafing, surfing and walk modifier properties. */
void ULimenMovementComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bEnableAirStrafing,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bEnableSurfing,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ReplicatedWalkMode,
		FDoRepLifetimeParams(COND_SimulatedOnly, REPNOTIFY_OnChanged, true))
}

/** @brief Initializes air strafing and applies the configured initial walk mode. */
void ULimenMovementComponent::BeginPlay()
{
	SetupAirStrafing();
	// Simulated proxies take the modifier from replication.
	if (GetOwnerRole() != ROLE_SimulatedProxy)
	{
		const EWalkModifier InitialWalkModifier = bSprintingEnabledByDefault ? EWalkModifier::Sprint : ( bSlowWalkEnabledByDefault ? EWalkModifier::SlowWalk : EWalkModifier::None );
		SetWalkModifier(InitialWalkModifier);
	}

	Super::BeginPlay();
}

/** @brief Performs normal movement ticking and optionally logs authority-side horizontal speed. */
void ULimenMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	if (bLogCurrentSpeed && GetOwner()->HasAuthority())
	{
		LimenLog(this, FString::Printf(TEXT("Speed: %f"), Velocity.Size2D()), ELogType::Log,
				 true, FName(TEXT("Speed")));
	}
}

/** @brief Lazily creates and returns client prediction data for Limen saved moves. */
FNetworkPredictionData_Client* ULimenMovementComponent::GetPredictionData_Client() const
{
	if (!ClientPredictionData)
	{
		ULimenMovementComponent* MutableThis = const_cast<ULimenMovementComponent*>(this);
		MutableThis->ClientPredictionData = new FNetworkPredictionData_Client_Limen(*this);
	}

	return ClientPredictionData;
}

/** @brief Selects sprint mode or restores the unmodified walking mode. */
void ULimenMovementComponent::SetSprintMode(const bool bEnabled)
{	
	SetWalkModifier(bEnabled ? EWalkModifier::Sprint : EWalkModifier::None);
}

/** @brief Reports sprint mode only while the character is walking. */
bool ULimenMovementComponent::IsSprinting() const
{
	return IsWalking() && WalkMode == EWalkModifier::Sprint;
}

/** @brief Selects slow-walk mode or restores the unmodified walking mode. */
void ULimenMovementComponent::SetSlowWalkMode(const bool bEnabled)
{
	SetWalkModifier(bEnabled ? EWalkModifier::SlowWalk : EWalkModifier::None);
}

/** @brief Reports slow-walk mode only while the character is moving on the ground. */
bool ULimenMovementComponent::IsSlowWalking() const
{
	return IsMovingOnGround() && WalkMode == EWalkModifier::SlowWalk;
}

/** @brief Changes the walk modifier once and applies the corresponding speed settings. */
void ULimenMovementComponent::SetWalkModifier(const EWalkModifier NewModifier)
{
	if (WalkMode == NewModifier) return;

	if (WalkMode == EWalkModifier::None)
	{
		MaxWalkSpeedCrouched_Cached = MaxWalkSpeedCrouched;
		MaxWalkSpeed_Cached = MaxWalkSpeed;
	}

	WalkMode = NewModifier;
	if (GetOwnerRole() == ROLE_Authority)
	{
		ReplicatedWalkMode = static_cast<uint8>(WalkMode);
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ReplicatedWalkMode, this);
	}
	OnWalkModeChanged(WalkMode);
}

/** @brief Returns the current walk modifier. */
ULimenMovementComponent::EWalkModifier ULimenMovementComponent::GetWalkModifier() const
{
	return WalkMode;
}

/** @brief Updates the sprinting maximum walk speed. */
void ULimenMovementComponent::SetMaxSprintSpeed(const float Multiplier)
{
	SprintSpeed = Multiplier;
}

/** @brief Returns the sprinting maximum walk speed. */
float ULimenMovementComponent::GetMaxSprintSpeed() const
{
	return SprintSpeed;
}

/** @brief Updates the maximum walk speed used while crouched and sprinting. */
void ULimenMovementComponent::SetCrouchSprintSpeed(const float Multiplier)
{
	CrouchSprintSpeed = Multiplier;
}

/** @brief Returns the maximum walk speed used while crouched and sprinting. */
float ULimenMovementComponent::GetCrouchSprintSpeed() const
{
	return CrouchSprintSpeed;
}

/** @brief Changes air-strafing state, marks the replicated property dirty and updates the air control override. */
void ULimenMovementComponent::SetAllowAirStrafing(const bool bAllow)
{
	bEnableAirStrafing = bAllow;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bEnableAirStrafing, this);
	SetupAirStrafing();
}

/** @brief Changes surfing state and marks the replicated property dirty. */
void ULimenMovementComponent::SetAllowSurfing(const bool bAllow)
{
	bEnableSurfing = bAllow;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bEnableSurfing, this);
}

/** @brief Decodes the compressed sprint/slow-walk bits and applies the resulting modifier. */
void ULimenMovementComponent::UpdateFromCompressedFlags(const uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);

	const bool bSprintEnabled = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
	const bool bSlowWalkEnabled = (Flags & FSavedMove_Character::FLAG_Custom_1) != 0;

	if (bSprintEnabled)
	{
		SetWalkModifier(EWalkModifier::Sprint);
	}
	else if (bSlowWalkEnabled)
	{
		SetWalkModifier(EWalkModifier::SlowWalk);
	}
	else
	{
		SetWalkModifier(EWalkModifier::None);
	}
}

/** @brief Runs base falling physics followed by custom air-strafing acceleration. */
void ULimenMovementComponent::PhysFalling(const float DeltaTime, const int32 Iterations)
{
	Super::PhysFalling(DeltaTime, Iterations);
	PhysAirStrafing(DeltaTime, Iterations);
}

/** @brief Adds bounded horizontal acceleration along the airborne wish direction. */
void ULimenMovementComponent::PhysAirStrafing(const float DeltaTime, const int32 Iterations)
{
	if (!bEnableAirStrafing) return;
	if (Iterations >= MaxSimulationIterations) return;

	const FVector WishVelocity = Acceleration.GetSafeNormal();
	const float WishSpeed = FMath::Min(Acceleration.Length(), MaxAirStrafeSpeed);

	const float CurrentSpeed = FVector::DotProduct(Velocity, WishVelocity);
	const float AddSpeed = WishSpeed - CurrentSpeed;
	if (AddSpeed <= 0.f) return;

	float AccelSpeed = Acceleration.Length() * AirAcceleration * DeltaTime;
	AccelSpeed = FMath::Min(AccelSpeed, AddSpeed);

	const FVector HorizontalWishVelocity(WishVelocity.X, WishVelocity.Y, 0.f);
	Velocity += AccelSpeed * HorizontalWishVelocity;
}

/** @brief Allows a jump while crouched when configured, including while falling. */
bool ULimenMovementComponent::CanAttemptJump() const
{
	if (!bAllowJumpingWhileCrouched) return Super::CanAttemptJump();

	// Falling included for double-jump and non-zero jump hold time,
	// but validated by character.
	return IsJumpAllowed() && (IsMovingOnGround() || IsFalling());
}

/** @brief Uses the base character slide calculation only when surfing is enabled. */
FVector ULimenMovementComponent::ComputeSlideVector(const FVector& Delta, const float Time, const FVector& Normal,
	const FHitResult& Hit) const
{
	return bEnableSurfing
		? Super::ComputeSlideVector(Delta, Time, Normal, Hit)
		: UPawnMovementComponent::ComputeSlideVector(Delta, Time, Normal, Hit);
}

/** @brief Delegates slope boosting to the base implementation. */
FVector ULimenMovementComponent::HandleSlopeBoosting(const FVector& SlideResult, const FVector& Delta, const float Time,
                                                     const FVector& Normal, const FHitResult& Hit) const
{
	return Super::HandleSlopeBoosting(SlideResult, Delta, Time, Normal, Hit);
}

/** @brief Applies the selected walk speeds and broadcasts the modifier change. */
void ULimenMovementComponent::OnWalkModeChanged(const EWalkModifier NewMode)
{
	check(NewMode == WalkMode)

	switch (NewMode)
	{
	case EWalkModifier::None:
		{
			MaxWalkSpeedCrouched = MaxWalkSpeedCrouched_Cached;
			MaxWalkSpeed = MaxWalkSpeed_Cached;
		}
		break;

	case EWalkModifier::SlowWalk:
		{
			MaxWalkSpeedCrouched = CrouchSlowWalkSpeed;
			MaxWalkSpeed = SlowWalkSpeed;
		}
		break;

	case EWalkModifier::Sprint:
		{
			MaxWalkSpeedCrouched = CrouchSprintSpeed;
			MaxWalkSpeed = SprintSpeed;
		}
		break;
	}

	OnWalkModifierChanged.Broadcast(NewMode);
}

/** @brief Disables built-in air-control and falling braking while custom air strafing is enabled, restoring them otherwise. */
void ULimenMovementComponent::SetupAirStrafing()
{
	if (bEnableAirStrafing == bAirStrafingOverrideApplied) return;

	if (bEnableAirStrafing)
	{
		AirControl_Original = AirControl;
		AirControlBoostMultiplier_Original = AirControlBoostMultiplier;
		AirControlBoostVelocityThreshold_Original = AirControlBoostVelocityThreshold;
		BrakingDecelerationFalling_Original = BrakingDecelerationFalling;

		AirControl = 0.f;
		AirControlBoostMultiplier = 0.f;
		AirControlBoostVelocityThreshold = 0.f;
		BrakingDecelerationFalling = 0.f;
	}
	else
	{
		AirControl = AirControl_Original;
		AirControlBoostMultiplier = AirControlBoostMultiplier_Original;
		AirControlBoostVelocityThreshold = AirControlBoostVelocityThreshold_Original;
		BrakingDecelerationFalling = BrakingDecelerationFalling_Original;
	}

	bAirStrafingOverrideApplied = bEnableAirStrafing;
}

/** @brief Applies or restores the air strafing override for the replicated state. */
void ULimenMovementComponent::OnRep_EnableAirStrafing()
{
	SetupAirStrafing();
}

/** @brief Applies the walk modifier received from the server. */
void ULimenMovementComponent::OnRep_ReplicatedWalkMode()
{
	SetWalkModifier(static_cast<EWalkModifier>(ReplicatedWalkMode));
}
