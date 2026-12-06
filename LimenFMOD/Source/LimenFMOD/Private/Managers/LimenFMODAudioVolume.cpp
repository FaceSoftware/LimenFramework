// Copyright © FaceSoftware. All rights reserved.


#include "Managers/LimenFMODAudioVolume.h"

#include "CompGeom/FitOrientedBox3.h"
#include "Components/BoxComponent.h"
#include "fmod_studio.hpp"


ALimenFMODAudioVolume::ALimenFMODAudioVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	VolumeBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("VolumeBounds"));
	RootComponent = VolumeBounds;

	Priority = 0;
}

void ALimenFMODAudioVolume::BeginPlay()
{
	VolumeBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	VolumeBounds->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::BoundsBeginOverlap);
	VolumeBounds->OnComponentEndOverlap.AddUniqueDynamic(this, &ThisClass::BoundsEndOverlap);

	CollisionActivationTimerHandle = GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]
	{
		VolumeBounds->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		VolumeBounds->UpdateBodySetup();
	}));

	Super::BeginPlay();
}

void ALimenFMODAudioVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(CollisionActivationTimerHandle);
	VolumeBounds->OnComponentBeginOverlap.RemoveAll(this);
	VolumeBounds->OnComponentEndOverlap.RemoveAll(this);

	TriggeringActors.Reset();
	UFMODBlueprintStatics::EventInstanceStop(EventInstance, true);

	Super::EndPlay(EndPlayReason);
}

void ALimenFMODAudioVolume::BoundsBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
											   UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
											   const FHitResult& SweepResult)
{
	IntersectingVolumes.RemoveAll([](const TWeakObjectPtr<ALimenFMODAudioVolume>& Volume)
	{
		return !Volume.IsValid();
	});

	if (auto* OtherAudioVolume = Cast<ALimenFMODAudioVolume>(OtherActor))
	{
		if (OtherAudioVolume->Priority < Priority)
		{
			IntersectingVolumes.AddUnique(TWeakObjectPtr(OtherAudioVolume));
		}
	}

	if (!CanActorTriggerThis(OtherActor)) return;
	TriggeringActors.RemoveAll([this](const TWeakObjectPtr<AActor>& Actor)
	{
		return !CanActorTriggerThis(Actor.Get());
	});
	TriggeringActors.AddUnique(TWeakObjectPtr(OtherActor));
	StartPlayingEvent();

	for (const auto& Volume : IntersectingVolumes)
	{
		Volume->StopPlayingEvent();
	}
}

void ALimenFMODAudioVolume::BoundsEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
											 UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	IntersectingVolumes.RemoveAll([](const TWeakObjectPtr<ALimenFMODAudioVolume>& Volume)
	{
		return !Volume.IsValid();
	});

	if (auto* OtherAudioVolume = Cast<ALimenFMODAudioVolume>(OtherActor))
	{
		IntersectingVolumes.Remove(TWeakObjectPtr(OtherAudioVolume));
	}

	const int32 Removed = TriggeringActors.Remove(TWeakObjectPtr(OtherActor));
	TriggeringActors.RemoveAll([this](const TWeakObjectPtr<AActor>& Actor)
	{
		return !CanActorTriggerThis(Actor.Get());
	});
	if (Removed == 0 || !TriggeringActors.IsEmpty()) return;
	StopPlayingEvent();

	int32 HighestPriority = -1;
	TWeakObjectPtr<ALimenFMODAudioVolume> VolumeToPlay = nullptr;
	for (const auto& Volume : IntersectingVolumes)
	{
		if (Volume.IsValid() && Volume->Priority > HighestPriority)
		{
			HighestPriority = Volume->Priority;
			VolumeToPlay = Volume;
		}
	}
	if (VolumeToPlay.IsValid()) VolumeToPlay->StartPlayingEvent();
}

bool ALimenFMODAudioVolume::CanActorTriggerThis(const AActor* Test) const
{
	return IsValid(Test) && !Test->IsActorBeingDestroyed()
		&& (ActorsAllowedToTrigger.IsEmpty() || ActorsAllowedToTrigger.Contains(Test->GetClass()));
}

void ALimenFMODAudioVolume::StartPlayingEvent()
{
	if (EventInstance.Instance && EventInstance.Instance->isValid())
	{
		FMOD_STUDIO_PLAYBACK_STATE State = FMOD_STUDIO_PLAYBACK_STOPPED;
		if (EventInstance.Instance->getPlaybackState(&State) == FMOD_OK
			&& State != FMOD_STUDIO_PLAYBACK_STOPPING)
		{
			// A queued start can still report STOPPED before FMOD processes it.
			return;
		}
	}

	EventInstance = UFMODBlueprintStatics::PlayEvent2D(this, AudioEvent.Get(), true);
}

void ALimenFMODAudioVolume::StopPlayingEvent()
{
	UFMODBlueprintStatics::EventInstanceStop(EventInstance, true);
}
