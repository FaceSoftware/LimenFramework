// Copyright © FaceSoftware. All rights reserved.


#include "Managers/LimenFMODAudioVolume.h"

#include "CompGeom/FitOrientedBox3.h"
#include "Components/BoxComponent.h"
#include "fmod_studio.hpp"


/** Creates the overlap bounds and initializes actor ticking and priority. */
ALimenFMODAudioVolume::ALimenFMODAudioVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	VolumeBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("VolumeBounds"));
	RootComponent = VolumeBounds;

	Priority = 0;
}

/** Binds overlap callbacks and defers collision activation until the next tick. */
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

/** Clears deferred activation, overlap callbacks, and any active event. */
void ALimenFMODAudioVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(CollisionActivationTimerHandle);
	VolumeBounds->OnComponentBeginOverlap.RemoveAll(this);
	VolumeBounds->OnComponentEndOverlap.RemoveAll(this);

	TriggeringActors.Reset();
	UFMODBlueprintStatics::EventInstanceStop(EventInstance, true);

	Super::EndPlay(EndPlayReason);
}

/** Records eligible overlaps, starts this event unless suppressed, and silences lower-priority volumes. */
void ALimenFMODAudioVolume::BoundsBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
											   UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
											   const FHitResult& SweepResult)
{
	IntersectingVolumes.RemoveAll([](const TWeakObjectPtr<ALimenFMODAudioVolume>& Volume)
	{
		return !Volume.IsValid();
	});
	HigherPriorityVolumes.RemoveAll([](const TWeakObjectPtr<ALimenFMODAudioVolume>& Volume)
	{
		return !Volume.IsValid();
	});

	if (auto* OtherAudioVolume = Cast<ALimenFMODAudioVolume>(OtherActor))
	{
		if (OtherAudioVolume->Priority < Priority)
		{
			IntersectingVolumes.AddUnique(TWeakObjectPtr(OtherAudioVolume));
		}
		else if (OtherAudioVolume->Priority > Priority)
		{
			HigherPriorityVolumes.AddUnique(TWeakObjectPtr(OtherAudioVolume));
			if (OtherAudioVolume->HasEligibleOccupant()) StopPlayingEvent();
		}
	}

	if (!CanActorTriggerThis(OtherActor)) return;
	TriggeringActors.RemoveAll([this](const TWeakObjectPtr<AActor>& Actor)
	{
		return !CanActorTriggerThis(Actor.Get());
	});
	TriggeringActors.AddUnique(TWeakObjectPtr(OtherActor));
	if (!IsSuppressed()) StartPlayingEvent();

	for (const auto& Volume : IntersectingVolumes)
	{
		Volume->StopPlayingEvent();
	}
}

/** Removes ended overlaps and resumes the highest-priority intersecting volume. */
void ALimenFMODAudioVolume::BoundsEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
											 UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	IntersectingVolumes.RemoveAll([](const TWeakObjectPtr<ALimenFMODAudioVolume>& Volume)
	{
		return !Volume.IsValid();
	});
	HigherPriorityVolumes.RemoveAll([](const TWeakObjectPtr<ALimenFMODAudioVolume>& Volume)
	{
		return !Volume.IsValid();
	});

	// Overlaps are reported per component; the actor stays until its last component leaves.
	if (IsValid(OtherActor) && !OtherActor->IsActorBeingDestroyed() && VolumeBounds->IsOverlappingActor(OtherActor)) return;

	if (auto* OtherAudioVolume = Cast<ALimenFMODAudioVolume>(OtherActor))
	{
		IntersectingVolumes.Remove(TWeakObjectPtr(OtherAudioVolume));
		HigherPriorityVolumes.Remove(TWeakObjectPtr(OtherAudioVolume));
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
		if (Volume.IsValid() && Volume->HasEligibleOccupant() && !Volume->IsSuppressed()
			&& Volume->Priority > HighestPriority)
		{
			HighestPriority = Volume->Priority;
			VolumeToPlay = Volume;
		}
	}
	if (VolumeToPlay.IsValid()) VolumeToPlay->StartPlayingEvent();
}

/** Checks actor validity and the configured allowed-class filter. */
bool ALimenFMODAudioVolume::CanActorTriggerThis(const AActor* Test) const
{
	return IsValid(Test) && !Test->IsActorBeingDestroyed()
		&& (ActorsAllowedToTrigger.IsEmpty()
			? !Test->IsA<ALimenFMODAudioVolume>()
			: ActorsAllowedToTrigger.Contains(Test->GetClass()));
}

/** Checks the tracked actors for at least one that can still trigger this volume. */
bool ALimenFMODAudioVolume::HasEligibleOccupant() const
{
	return TriggeringActors.ContainsByPredicate([this](const TWeakObjectPtr<AActor>& Actor)
	{
		return CanActorTriggerThis(Actor.Get());
	});
}

/** Checks whether any intersecting higher-priority volume is occupied. */
bool ALimenFMODAudioVolume::IsSuppressed() const
{
	return HigherPriorityVolumes.ContainsByPredicate([](const TWeakObjectPtr<ALimenFMODAudioVolume>& Volume)
	{
		return Volume.IsValid() && Volume->HasEligibleOccupant();
	});
}

/** Starts playback unless an instance is already playing or has a queued start. */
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

/** Stops this volume's FMOD event with fadeout. */
void ALimenFMODAudioVolume::StopPlayingEvent()
{
	UFMODBlueprintStatics::EventInstanceStop(EventInstance, true);
}
