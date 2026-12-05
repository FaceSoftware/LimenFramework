// Copyright Face Software. All Rights Reserved.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/Character.h"
#include "Managers/LimenFMODAudioVolume.h"

struct FLimenFMODVolumeTestAccess
{
	static bool CanTrigger(const ALimenFMODAudioVolume* Volume, const AActor* Actor)
	{
		return Volume->CanActorTriggerThis(Actor);
	}

	static void RestrictToCharacters(ALimenFMODAudioVolume* Volume)
	{
		Volume->ActorsAllowedToTrigger = {ACharacter::StaticClass()};
	}

	static void BeginOverlap(ALimenFMODAudioVolume* Volume, AActor* Other)
	{
		Volume->BoundsBeginOverlap(nullptr, Other, nullptr, 0, false, FHitResult());
	}

	static void EndOverlap(ALimenFMODAudioVolume* Volume, AActor* Other)
	{
		Volume->BoundsEndOverlap(nullptr, Other, nullptr, 0);
	}

	static void SetPriority(ALimenFMODAudioVolume* Volume, int32 Priority)
	{
		Volume->Priority = Priority;
	}

	static int32 IntersectionCount(const ALimenFMODAudioVolume* Volume)
	{
		return Volume->IntersectingVolumes.Num();
	}

	static void SetEvent(ALimenFMODAudioVolume* Volume, UFMODEvent* Event) { Volume->AudioEvent = Event; }
	static FMOD::Studio::EventInstance* Instance(const ALimenFMODAudioVolume* Volume) { return Volume->EventInstance.Instance; }

	static void Allow(ALimenFMODAudioVolume* Volume, UClass* Class) { Volume->ActorsAllowedToTrigger.Add(Class); }
	static int32 Count(const ALimenFMODAudioVolume* Volume) { return Volume->IntersectingVolumes.Num(); }
	static void AddInvalid(ALimenFMODAudioVolume* Volume) { Volume->IntersectingVolumes.AddDefaulted(); }
	static void Enter(ALimenFMODAudioVolume* Volume, AActor* Actor)
	{
		Volume->BoundsBeginOverlap(nullptr, Actor, nullptr, 0, false, FHitResult());
	}
	static void Leave(ALimenFMODAudioVolume* Volume, AActor* Actor)
	{
		Volume->BoundsEndOverlap(nullptr, Actor, nullptr, 0);
	}
};

#endif