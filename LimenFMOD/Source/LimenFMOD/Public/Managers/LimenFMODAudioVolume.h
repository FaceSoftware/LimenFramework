// Copyright © FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "FMODBlueprintStatics.h"
#include "TimerManager.h"
#include "Actors/LimenGameplayActor.h"
#include "LimenFMODAudioVolume.generated.h"

class UBoxComponent;

UCLASS(DisplayName="Limen FMOD Audio Volume")
/** Plays a 2D FMOD event while eligible actors overlap this prioritized volume. */
class LIMENFMOD_API ALimenFMODAudioVolume : public ALimenGameplayActor
{
	GENERATED_BODY()

public:
	/** Creates the bounds component and initializes volume priority. */
	ALimenFMODAudioVolume();
	/** Binds overlap handling and activates collision on the next tick. */
	virtual void BeginPlay() override;
	/** Clears pending activation, overlap bindings, and active playback. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	/** Collision bounds used to detect volume and actor overlaps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="FMOD Audio Volume")
	TObjectPtr<UBoxComponent> VolumeBounds;
	/** Actor classes permitted to activate this volume; an empty list permits any class except audio volumes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="FMOD Audio Volume")
	TArray<TSubclassOf<AActor>> ActorsAllowedToTrigger;
	/** Event played in 2D while the volume is active. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="FMOD Audio Volume")
	TObjectPtr<UFMODEvent> AudioEvent;
	/** Relative priority used to resolve playback between intersecting volumes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="FMOD Audio Volume", meta=(ClampMin="0"))
	int32 Priority;

	/** Tracks a new overlap and starts this volume when an eligible actor enters. */
	UFUNCTION()
	virtual void BoundsBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
									UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
									const FHitResult& SweepResult);
	/** Removes an overlap and resumes the highest-priority remaining volume if needed. */
	UFUNCTION()
	virtual void BoundsEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
								  UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	/** Returns whether the actor is valid and permitted by the configured class list. */
	bool CanActorTriggerThis(const AActor* Test) const;

private:
	friend struct FLimenFMODVolumeTestAccess;

	/** FMOD event instance owned by this volume. */
	FFMODEventInstance EventInstance = {};
	/** Deferred collision activation scheduled at begin play. */
	FTimerHandle CollisionActivationTimerHandle;
	/** Lower-priority volumes currently intersecting this volume. */
	TArray<TWeakObjectPtr<ALimenFMODAudioVolume>> IntersectingVolumes;
	/** Higher-priority volumes currently intersecting this volume. */
	TArray<TWeakObjectPtr<ALimenFMODAudioVolume>> HigherPriorityVolumes;
	/** Eligible actors currently overlapping this volume. */
	TArray<TWeakObjectPtr<AActor>> TriggeringActors;

	/** Starts or restarts this volume's FMOD event unless already playing or queued. */
	void StartPlayingEvent();
	/** Stops this volume's FMOD event with fadeout. */
	void StopPlayingEvent();
	/** Returns whether an eligible actor is currently tracked by this volume. */
	bool HasEligibleOccupant() const;
	/** Returns whether an occupied higher-priority volume silences this one. */
	bool IsSuppressed() const;
};
