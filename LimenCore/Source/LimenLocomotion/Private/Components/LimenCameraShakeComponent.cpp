// Copyright Face Software. All Rights Reserved.


/**
 * @file
 * Speed-scaled camera shake component implementation: starts/stops the shake with activation
 * and rescales it each tick based on the owner pawn's velocity.
 */

#include "Components/LimenCameraShakeComponent.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Shakes/PerlinNoiseCameraShakePattern.h"
#include "Shakes/WaveOscillatorCameraShakePattern.h"


/** @brief Initializes tick behavior, automatic activation and empty shake/velocity caches. */
ULimenCameraShakeComponent::ULimenCameraShakeComponent(const FObjectInitializer& ObjectInitializer) :
	Super(ObjectInitializer), VelocityPtr(nullptr), CachedSpeed(0)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 1.f / 64.f;
	PrimaryComponentTick.bTickEvenWhenPaused = false;
	bAllowConcurrentTick = true;
	bAutoActivate = true;

	VelocityPtr = nullptr;
	CameraShakePtr = nullptr;
	CameraShake = nullptr;
}

/** @brief Caches owner movement velocity and synchronizes shake playback with activation state. */
void ULimenCameraShakeComponent::BeginPlay()
{
	Super::BeginPlay();
	
	MovementComponent = GetOwner()->GetComponentByClass<UPawnMovementComponent>();
	VelocityPtr = MovementComponent.IsValid() ? &MovementComponent->Velocity : nullptr;

	IsActive() ? Activate(true) : Deactivate();
}

/** @brief Updates the active shake scale when the owner's speed changes. */
void ULimenCameraShakeComponent::TickComponent(const float DeltaTime, const ELevelTick TickType,
                                               FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (const TOptional<const float> CurrentSpeed = GetSpeed(); CurrentSpeed.IsSet())
	{
		if (!FMath::IsNearlyEqual(CachedSpeed, *CurrentSpeed) && CameraShakePtr)
		{		
			if (FastestSpeedScale.A > KINDA_SMALL_NUMBER)
			{
				float NewScale = *CurrentSpeed * FastestSpeedScale.B / FastestSpeedScale.A;
				if (NewScale > FastestSpeedScale.B)
				{
					NewScale = FastestSpeedScale.B;
				}
				else if (NewScale < SlowestSpeedScale.B)
				{
					NewScale = SlowestSpeedScale.B;
				}

				FMinimalViewInfo Temp;
				CameraShakePtr->ShakeScale = NewScale;
			}
			CachedSpeed = *CurrentSpeed;
		}
	}
}

/** @brief Starts this source's shake on the owning player's camera and resets the speed cache. */
void ULimenCameraShakeComponent::Activate(bool bReset)
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	const APlayerController* PlayerController = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
	if (PlayerController != nullptr && PlayerController->PlayerCameraManager != nullptr)
	{
		if (CameraShakePtr != nullptr)
		{
			PlayerController->PlayerCameraManager->StopCameraShake(CameraShakePtr.Get(), true);
			CameraShakePtr->ConditionalBeginDestroy();
			CameraShakePtr = nullptr;
		}

		CameraShakePtr = PlayerController->PlayerCameraManager->StartCameraShakeFromSource(CameraShake, this, 1.f, ECameraShakePlaySpace::CameraLocal);

		if (CameraShakePtr != nullptr)
		{
			PerlinNoisePattern = Cast<UPerlinNoiseCameraShakePattern>(CameraShakePtr->GetRootShakePattern());
			WaveOscillatorPattern = Cast<UWaveOscillatorCameraShakePattern>(CameraShakePtr->GetRootShakePattern());
		}
	}

	// Force an update
	CachedSpeed = -1.f;

	Super::Activate(bReset);
}

/** @brief Stops and destroys the current shake before deactivating the component. */
void ULimenCameraShakeComponent::Deactivate()
{
	if (CameraShakePtr != nullptr && CameraShakePtr->IsActive())
	{
		const APawn* OwnerPawn = Cast<APawn>(GetOwner());
		const APlayerController* PlayerController = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
		if (PlayerController != nullptr && PlayerController->PlayerCameraManager != nullptr)
		{
			PlayerController->PlayerCameraManager->StopCameraShake(CameraShakePtr.Get(), true);
		}

		CameraShakePtr->ConditionalBeginDestroy();
		CameraShakePtr = nullptr;
	}

	Super::Deactivate();
}

/** @brief Returns the cached movement velocity magnitude, or unset if velocity is unavailable. */
TOptional<const float> ULimenCameraShakeComponent::GetSpeed() const
{
	if (VelocityPtr == nullptr || !MovementComponent.IsValid())
	{
		return TOptional<const float>();
	}

	return VelocityPtr->Length();
}
