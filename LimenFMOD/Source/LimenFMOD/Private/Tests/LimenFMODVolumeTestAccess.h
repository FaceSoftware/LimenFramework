// Copyright Face Software. All Rights Reserved.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/Character.h"
#include "Managers/LimenFMODAudioVolume.h"

/** Provides controlled access to private audio-volume state for automation tests. */
struct FLimenFMODVolumeTestAccess
{
	/** Exposes the production trigger-eligibility check. */
	static bool CanTrigger(const ALimenFMODAudioVolume* Volume, const AActor* Actor)
	{
		return Volume->CanActorTriggerThis(Actor);
	}

	/** Restricts the volume's trigger filter to character actors. */
	static void RestrictToCharacters(ALimenFMODAudioVolume* Volume)
	{
		Volume->ActorsAllowedToTrigger = {ACharacter::StaticClass()};
	}

	/** Invokes the volume's begin-overlap handler for a test actor. */
	static void BeginOverlap(ALimenFMODAudioVolume* Volume, AActor* Other)
	{
		Volume->BoundsBeginOverlap(nullptr, Other, nullptr, 0, false, FHitResult());
	}

	/** Invokes the volume's end-overlap handler for a test actor. */
	static void EndOverlap(ALimenFMODAudioVolume* Volume, AActor* Other)
	{
		Volume->BoundsEndOverlap(nullptr, Other, nullptr, 0);
	}

	/** Sets volume priority for overlap arbitration tests. */
	static void SetPriority(ALimenFMODAudioVolume* Volume, int32 Priority)
	{
		Volume->Priority = Priority;
	}

	/** Returns the number of tracked intersecting volumes. */
	static int32 IntersectionCount(const ALimenFMODAudioVolume* Volume)
	{
		return Volume->IntersectingVolumes.Num();
	}

	/** Assigns the event used by the tested volume. */
	static void SetEvent(ALimenFMODAudioVolume* Volume, UFMODEvent* Event) { Volume->AudioEvent = Event; }
	/** Returns the FMOD event instance stored by the tested volume. */
	static FMOD::Studio::EventInstance* Instance(const ALimenFMODAudioVolume* Volume) { return Volume->EventInstance.Instance; }

	/** Adds a class to the volume's allowed trigger classes. */
	static void Allow(ALimenFMODAudioVolume* Volume, UClass* Class) { Volume->ActorsAllowedToTrigger.Add(Class); }
	/** Returns the tracked intersection count. */
	static int32 Count(const ALimenFMODAudioVolume* Volume) { return Volume->IntersectingVolumes.Num(); }
	/** Returns the number of tracked triggering actors. */
	static int32 TriggeringCount(const ALimenFMODAudioVolume* Volume) { return Volume->TriggeringActors.Num(); }
	/** Exposes the production priority-suppression check. */
	static bool IsSuppressed(const ALimenFMODAudioVolume* Volume) { return Volume->IsSuppressed(); }
	/** Adds an invalid weak volume entry to test stale-entry cleanup. */
	static void AddInvalid(ALimenFMODAudioVolume* Volume) { Volume->IntersectingVolumes.AddDefaulted(); }
	/** Sends a begin-overlap callback through the production handler. */
	static void Enter(ALimenFMODAudioVolume* Volume, AActor* Actor)
	{
		Volume->BoundsBeginOverlap(nullptr, Actor, nullptr, 0, false, FHitResult());
	}
	/** Sends an end-overlap callback through the production handler. */
	static void Leave(ALimenFMODAudioVolume* Volume, AActor* Actor)
	{
		Volume->BoundsEndOverlap(nullptr, Actor, nullptr, 0);
	}
};

#endif