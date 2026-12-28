// Copyright Face Software. All Rights Reserved.


/**
 * @file
 * Footstep audio implementation: velocity-driven step timing/volume, physical material
 * lookup for surface sounds and AI hearing noise registration.
 */

#include "Components/LimenStepAudioComponent.h"

#include "TimerManager.h"
#include "DataAssets/LimenCharacterMovementAudioData.h"
#include "Engine/HitResult.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Perception/AIPerceptionSystem.h"
#include "Perception/AISense_Hearing.h"
#include "PhysicalMaterials/PhysicalMaterial.h"


/** @brief Configures the component's tick cadence and default footstep audio settings. */
ULimenStepAudioComponent::ULimenStepAudioComponent() : Super()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bRunOnAnyThread = false;
	PrimaryComponentTick.TickInterval = 1.f / 32.f;
	bDisableParameterUpdatesWhilePlaying = true;

	bPlayIn3DSpace = true;
	LineTraceTolerance = 10.0;
	Sound = nullptr;
	LineTraceCollisionChannel = ECC_Visibility;
	MinimumSilentSpeed = 400;
	bCanPlayMultipleInstances = true;
	CachedAudioDelayAndVolumeLevel = FVector2D();
}

/** @brief Sets up ground trace parameters and caches movement and AI perception references. */
void ULimenStepAudioComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!bPlayIn3DSpace)
	{
		bAllowSpatialization = false;
	}
	AuthoredAttenuation = AttenuationSettings;

	QueryParams.AddIgnoredActor(GetOwner());
	QueryParams.bReturnPhysicalMaterial = true;

	OwnerMovement = GetOwner()->GetComponentByClass<UPawnMovementComponent>();

	UAISystem* AISystem = Cast<UAISystem>(GetWorld()->GetAISystem());
	if (AISystem != nullptr)
	{
		AIPerceptionSystem = AISystem->GetPerceptionSystem();
	}
}

/** @brief Clears pending step playback and releases references when play ends. */
void ULimenStepAudioComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	
	if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(StepsTimer);
	AttenuationSettings = AuthoredAttenuation;
	OwnerMovement.Reset();
	AIPerceptionSystem.Reset();
	CurrentAudioData.Reset();
	CurrentPhysicalMaterial.Reset();
	CurrentAudio.Reset();
}

/** @brief Updates the next step's sound, volume and timer from the owner's movement and surface. */
void ULimenStepAudioComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	if (!OwnerMovement.IsValid() || !GetWorld()) return;
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const double CurrentVelocity = OwnerMovement->Velocity.Length();
	const FVector2D SoundDelayAndVolume = GetStepAudioDelayAndVolumeLevelForVelocity(CurrentVelocity);
	const UPhysicalMaterial* PhysicalMaterial = GetStepPhysicalMaterial();
	USoundBase* SoundToPlay = PhysicalMaterial == nullptr ? nullptr : GetStepSoundToPlay(PhysicalMaterial);

	if (!FMath::IsNearlyZero(CurrentVelocity))
	{
		SetVolumeMultiplier(SoundDelayAndVolume.Y);
		if (!GetWorld()->GetTimerManager().IsTimerActive(StepsTimer))
		{
			GetWorld()->GetTimerManager().SetTimer(StepsTimer, this, &ThisClass::PlayStepAudio, SoundDelayAndVolume.X, false);
		}
		
		CachedAudioDelayAndVolumeLevel.X = SoundDelayAndVolume.X;
		CachedAudioDelayAndVolumeLevel.Y = SoundDelayAndVolume.Y;
		CurrentPhysicalMaterial = TStrongObjectPtr(PhysicalMaterial);
		CurrentAudio = TStrongObjectPtr(SoundToPlay);
	}
}

/** @brief Plays the cached step sound and reports sufficiently loud movement to AI perception. */
void ULimenStepAudioComponent::PlayStepAudio()
{
	if (!OwnerMovement.IsValid() || !GetWorld()) return;
	Sound = CurrentAudio.Get();
	USoundAttenuation* StepAttenuation = CurrentAudioData != nullptr ? CurrentAudioData->Attenuation.LoadSynchronous() : nullptr;
	AttenuationSettings = StepAttenuation != nullptr ? StepAttenuation : AuthoredAttenuation.Get();
	Play(0);
	if (OwnerMovement->Velocity.Length() >= MinimumSilentSpeed)
	{
		RegisterAudioEventForAI();
	}
}

/** @brief Traces below the owner and returns the physical material hit, if any. */
UPhysicalMaterial* ULimenStepAudioComponent::GetStepPhysicalMaterial() const
{
	FVector Origin, BoxExtent;
	GetOwner()->GetActorBounds(true, Origin, BoxExtent);
	
	FHitResult OutHit;
	const FVector End = Origin + FVector(0.0, 0.0, -BoxExtent.Z - LineTraceTolerance);
	GetWorld()->LineTraceSingleByChannel(OutHit, Origin, End, LineTraceCollisionChannel, QueryParams);

	return OutHit.PhysMaterial.Get();
}

/** @brief Finds nearest speed keys and linearly interpolates delay and volume, clamping outside the curve. */
FVector2D ULimenStepAudioComponent::GetStepAudioDelayAndVolumeLevelForVelocity(const double Velocity) const
{
	if (StepsSoundDelayBySpeed.IsEmpty())
	{
		return FVector2D::Zero();
	}
	
	// Find the closest lower and upper velocities independently of map iteration order.
	double LowerVelocity = 0.0;
	double UpperVelocity = 0.0;
	const FVector2D* LowerValue = nullptr;
	const FVector2D* UpperValue = nullptr;
	for (const auto& Elem : StepsSoundDelayBySpeed)
	{
		if (Elem.Key <= Velocity && (!LowerValue || Elem.Key > LowerVelocity))
		{
			LowerVelocity = Elem.Key;
			LowerValue = &Elem.Value;
		}
		if (Elem.Key >= Velocity && (!UpperValue || Elem.Key < UpperVelocity))
		{
			UpperVelocity = Elem.Key;
			UpperValue = &Elem.Value;
		}
	}

	if (!LowerValue) return UpperValue ? *UpperValue : FVector2D::Zero();
	if (!UpperValue || LowerVelocity == UpperVelocity) return *LowerValue;

	// Interpolate between the lower and upper velocities
	const double Alpha = (Velocity - LowerVelocity) / (UpperVelocity - LowerVelocity);

	// Linear interpolation
	return FMath::Lerp(*LowerValue, *UpperValue, Alpha);
}

/** @brief Resolves the configured sound data matching a physical material, or returns null. */
USoundBase* ULimenStepAudioComponent::GetStepSoundToPlay(const UPhysicalMaterial* PhysicalMaterial)
{
	check(PhysicalMaterial != nullptr);

#if WITH_EDITOR

	for (auto& Element : SoundSettingsList)
	{
		ensureAlways(!Element.IsNull());
	}

#endif
	
	for (const TSoftObjectPtr<ULimenCharacterMovementAudioData>& Data : SoundSettingsList)
	{
		if (Data.IsNull())
		{
			continue;
		}

		if (Data.LoadSynchronous()->PhysicalMaterial == PhysicalMaterial)
		{
			CurrentAudioData = TStrongObjectPtr(Data.LoadSynchronous());
			Data->Attenuation.LoadSynchronous();
			return Data->StepsAudio.LoadSynchronous();
		}
	}
	
	CurrentAudioData.Reset();
	return nullptr;
}

/** @brief Sends a hearing event with range derived from the active sound attenuation. */
void ULimenStepAudioComponent::RegisterAudioEventForAI() const
{
	if (!AIPerceptionSystem.IsValid())
	{
		return;
	}
	
	float Distance = 1000;
	if (CurrentAudioData != nullptr && CurrentAudioData->Attenuation != nullptr)
	{
		Distance = CurrentAudioData->Attenuation->Attenuation.FalloffDistance;
	}
	const FAINoiseEvent Event(GetOwner(), GetComponentLocation(), 1, Distance);
	AIPerceptionSystem->OnEvent(Event);
}
