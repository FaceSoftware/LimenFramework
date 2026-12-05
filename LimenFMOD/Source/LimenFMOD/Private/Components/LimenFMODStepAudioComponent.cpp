// Copyright FaceSoftware. All rights reserved.


#include "Components/LimenFMODStepAudioComponent.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PawnMovementComponent.h"


ULimenFMODStepAudioComponent::ULimenFMODStepAudioComponent() : DistanceBetweenSteps(40.f), DistanceAccumulator(0.f)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bRunOnAnyThread = false;
	PrimaryComponentTick.bHighPriority = true;
}

void ULimenFMODStepAudioComponent::BeginPlay()
{
	Super::BeginPlay();
	
	MovementComponent = GetOwner()->GetComponentByClass<UCharacterMovementComponent>();
	if (MovementComponent.IsValid())
	{
		LastBasedPosition = MovementComponent->GetActorFeetLocationBased();
	}
}

void ULimenFMODStepAudioComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	if (UNLIKELY(ShouldPlayStepAudio()))
	{
		Event = FindFloorMaterialAudio(GetFloorMaterial());
		Play();
	}
	SetComponentTickEnabled(true);
}

void ULimenFMODStepAudioComponent::Activate(bool bReset)
{
	if (bReset || ShouldActivate()==true)
	{
		DistanceAccumulator = 0;
		if (MovementComponent.IsValid())
		{
			LastBasedPosition = MovementComponent->GetActorFeetLocationBased();
		}
		SetComponentTickEnabled(true);
		SetActiveFlag(true);

		OnComponentActivated.Broadcast(this, bReset);
	}
}

void ULimenFMODStepAudioComponent::Deactivate()
{
	if (ShouldActivate() == false)
	{
		Stop();
		SetComponentTickEnabled(false);
		SetActiveFlag(false);

		OnComponentDeactivated.Broadcast(this);
	}
}

bool ULimenFMODStepAudioComponent::ShouldPlayStepAudio() const
{
	if (UNLIKELY(!MovementComponent.IsValid())) { return false; }

	const FBasedPosition CurrentBasedPosition = MovementComponent->GetActorFeetLocationBased();
	const double FrameDistance = FVector::Distance(*CurrentBasedPosition, *LastBasedPosition);
	LastBasedPosition = CurrentBasedPosition;
	if (!MovementComponent->CurrentFloor.bWalkableFloor || !FMath::IsFinite(DistanceBetweenSteps) || DistanceBetweenSteps <= 0.f)
	{
		DistanceAccumulator = 0;
		return false;
	}
	
	DistanceAccumulator += FrameDistance;
	if (UNLIKELY(DistanceAccumulator >= DistanceBetweenSteps))
	{
		DistanceAccumulator = FMath::Fmod(DistanceAccumulator, static_cast<double>(DistanceBetweenSteps));
		return true;
	}
	return false;
}

UPhysicalMaterial* ULimenFMODStepAudioComponent::GetFloorMaterial() const
{
	check(MovementComponent.IsValid())
	return MovementComponent->CurrentFloor.HitResult.PhysMaterial.Get();
}

UFMODEvent* ULimenFMODStepAudioComponent::FindFloorMaterialAudio(UPhysicalMaterial* Material) const
{
	FLimenFMODStepAudioData ComparableData;
	ComparableData.PhysicalMaterial = Material;
	const FLimenFMODStepAudioData* DataPtr = SoundSettingsList.Find(ComparableData);
	return DataPtr ? DataPtr->StepsAudio.Get() : nullptr;
}
