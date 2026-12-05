// Copyright Face Software. All Rights Reserved.


#include "Components/LimenStepAudioComponent.h"

#include "TimerManager.h"
#include "DataAssets/LimenCharacterMovementAudioData.h"
#include "Engine/HitResult.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Perception/AIPerceptionSystem.h"
#include "Perception/AISense_Hearing.h"
#include "PhysicalMaterials/PhysicalMaterial.h"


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
	PreviousVelocity = 0;
	bCanPlayMultipleInstances = true;
	CachedAudioDelayAndVolumeLevel = FVector2D();
}

void ULimenStepAudioComponent::BeginPlay()
{
	Super::BeginPlay();

	QueryParams.AddIgnoredActor(GetOwner());
	QueryParams.bReturnPhysicalMaterial = true;

	OwnerMovement = GetOwner()->GetComponentByClass<UPawnMovementComponent>();

	UAISystem* AISystem = Cast<UAISystem>(GetWorld()->GetAISystem());
	if (AISystem != nullptr)
	{
		AIPerceptionSystem = AISystem->GetPerceptionSystem();
	}
}

void ULimenStepAudioComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	
	if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(StepsTimer);
	OwnerMovement.Reset();
	AIPerceptionSystem.Reset();
	CurrentAudioData.Reset();
	CurrentPhysicalMaterial.Reset();
	CurrentAudio.Reset();
}

void ULimenStepAudioComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	if (!OwnerMovement.IsValid() || !GetWorld()) return;
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const double CurrentVelocity = OwnerMovement->Velocity.Length();
	const FVector2D SoundDelayAndVolume = GetStepAudioDelayAndVolumeLevelForVelocity(CurrentVelocity);
	const UPhysicalMaterial* PhysicalMaterial = GetStepPhysicalMaterial();
	USoundBase* SoundToPlay = PhysicalMaterial == nullptr ? nullptr : GetStepSoundToPlay(PhysicalMaterial);

	if (!FMath::IsNearlyZero(CurrentVelocity) && !FMath::IsNearlyEqualByULP(CurrentVelocity, PreviousVelocity, 0))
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
		
		PreviousVelocity = CurrentVelocity;
	}
}

void ULimenStepAudioComponent::PlayStepAudio()
{
	if (!OwnerMovement.IsValid() || !GetWorld()) return;
	Sound = CurrentAudio.Get();
	Play(0);
	if (OwnerMovement->Velocity.Length() >= MinimumSilentSpeed)
	{
		RegisterAudioEventForAI();
	}
}

UPhysicalMaterial* ULimenStepAudioComponent::GetStepPhysicalMaterial() const
{
	FVector Origin, BoxExtent;
	GetOwner()->GetActorBounds(true, Origin, BoxExtent);
	
	FHitResult OutHit;
	const FVector End = Origin + FVector(0.0, 0.0, -BoxExtent.Z - LineTraceTolerance);
	GetWorld()->LineTraceSingleByChannel(OutHit, Origin, End, LineTraceCollisionChannel, QueryParams);

	return OutHit.PhysMaterial.Get();
}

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
			return Data->StepsAudio.LoadSynchronous();
		}
	}
	
	return nullptr;
}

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
