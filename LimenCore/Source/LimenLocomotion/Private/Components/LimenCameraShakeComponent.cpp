// Copyright Face Software. All Rights Reserved.


#include "Components/LimenCameraShakeComponent.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Shakes/PerlinNoiseCameraShakePattern.h"
#include "Shakes/WaveOscillatorCameraShakePattern.h"


ULimenCameraShakeComponent::ULimenCameraShakeComponent(const FObjectInitializer& ObjectInitializer) :
	Super(ObjectInitializer), VelocityPtr(nullptr), CachedSpeed(0)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 1 / 64;
	PrimaryComponentTick.bTickEvenWhenPaused = false;
	bAllowConcurrentTick = true;
	bAutoActivate = true;

	VelocityPtr = nullptr;
	CameraShakePtr = nullptr;
	CameraShake = nullptr;
}

void ULimenCameraShakeComponent::BeginPlay()
{
	Super::BeginPlay();
	
	MovementComponent = GetOwner()->GetComponentByClass<UPawnMovementComponent>();
	VelocityPtr = &MovementComponent->Velocity;

	IsActive() ? Activate(true) : Deactivate();
}

void ULimenCameraShakeComponent::TickComponent(const float DeltaTime, const ELevelTick TickType,
                                               FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (const TOptional<const float> CurrentSpeed = GetSpeed(); CurrentSpeed.IsSet())
	{
		if (!FMath::IsNearlyEqual(CachedSpeed, *CurrentSpeed) && CameraShakePtr)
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
			CachedSpeed = *CurrentSpeed;
		}
	}
}

void ULimenCameraShakeComponent::Activate(bool bReset)
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	const APlayerController* PlayerController = Cast<APlayerController>(OwnerPawn->GetController());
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

void ULimenCameraShakeComponent::Deactivate()
{
	if (CameraShakePtr != nullptr && CameraShakePtr->IsActive())
	{
		const APawn* OwnerPawn = Cast<APawn>(GetOwner());
		const APlayerController* PlayerController = Cast<APlayerController>(OwnerPawn->GetController());
		if (PlayerController != nullptr && PlayerController->PlayerCameraManager != nullptr)
		{
			PlayerController->PlayerCameraManager->StopCameraShake(CameraShakePtr.Get(), true);
		}

		CameraShakePtr->ConditionalBeginDestroy();
		CameraShakePtr = nullptr;
	}

	Super::Deactivate();
}

TOptional<const float> ULimenCameraShakeComponent::GetSpeed() const
{
	if (VelocityPtr == nullptr)
	{
		return TOptional<const float>();
	}

	return VelocityPtr->Length();
}
