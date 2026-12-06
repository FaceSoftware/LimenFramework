// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Managers/LimenFMODAudioVolume.h"
#include "LimenFMODVolumeTestAccess.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODVolumeFilterTest, "Limen.FMOD.Volumes.TriggerFilter",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenFMODVolumeFilterTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
	auto* Volume = World->SpawnActor<ALimenFMODAudioVolume>();
	auto* Actor = World->SpawnActor<AActor>();
	auto* Character = World->SpawnActor<ACharacter>();
	if (!TestNotNull(TEXT("Volume"), Volume) || !TestNotNull(TEXT("Actor"), Actor) || !TestNotNull(TEXT("Character"), Character)) { return false; }
	TestTrue(TEXT("Empty allow list accepts valid actors"), FLimenFMODVolumeTestAccess::CanTrigger(Volume, Actor));
	TestFalse(TEXT("Null is never a triggering actor"), FLimenFMODVolumeTestAccess::CanTrigger(Volume, nullptr));
	FLimenFMODVolumeTestAccess::Allow(Volume, AActor::StaticClass());
	TestTrue(TEXT("Listed exact class is accepted"), FLimenFMODVolumeTestAccess::CanTrigger(Volume, Actor));
	TestFalse(TEXT("Allow list retains exact-class semantics"), FLimenFMODVolumeTestAccess::CanTrigger(Volume, Character));
	FLimenFMODVolumeTestAccess::Allow(Volume, ACharacter::StaticClass());
	TestTrue(TEXT("Additional listed class is accepted"), FLimenFMODVolumeTestAccess::CanTrigger(Volume, Character));
	TestFalse(TEXT("Restricted list rejects null"), FLimenFMODVolumeTestAccess::CanTrigger(Volume, nullptr));
	Actor->Destroy();
	TestFalse(TEXT("Destroyed actors cannot trigger playback"), FLimenFMODVolumeTestAccess::CanTrigger(Volume, Actor));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODVolumeOverlapTest, "Limen.FMOD.Volumes.OverlapBookkeeping",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenFMODVolumeOverlapTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	auto* High = World->SpawnActor<ALimenFMODAudioVolume>();
	auto* Low = World->SpawnActor<ALimenFMODAudioVolume>();
	auto* Equal = World->SpawnActor<ALimenFMODAudioVolume>();
	if (!TestNotNull(TEXT("High volume"), High) || !TestNotNull(TEXT("Low volume"), Low) || !TestNotNull(TEXT("Equal volume"), Equal)) { return false; }
	FLimenFMODVolumeTestAccess::SetPriority(High, 10);
	FLimenFMODVolumeTestAccess::SetPriority(Equal, 10);
	FLimenFMODVolumeTestAccess::Allow(High, ACharacter::StaticClass());
	FLimenFMODVolumeTestAccess::Enter(High, Equal);
	TestEqual(TEXT("Equal priorities do not suppress each other"), FLimenFMODVolumeTestAccess::Count(High), 0);
	FLimenFMODVolumeTestAccess::Enter(Low, High);
	TestEqual(TEXT("Lower priority cannot suppress higher priority"), FLimenFMODVolumeTestAccess::Count(Low), 0);
	FLimenFMODVolumeTestAccess::Enter(High, Low);
	FLimenFMODVolumeTestAccess::Enter(High, Low);
	TestEqual(TEXT("Repeated overlap notifications track a volume once"), FLimenFMODVolumeTestAccess::Count(High), 1);
	FLimenFMODVolumeTestAccess::SetPriority(Low, 20);
	FLimenFMODVolumeTestAccess::Leave(High, Low);
	TestEqual(TEXT("Leaving removes the volume even if its priority changed"), FLimenFMODVolumeTestAccess::Count(High), 0);
	FLimenFMODVolumeTestAccess::Leave(High, Low);
	TestEqual(TEXT("Repeated removal is harmless"), FLimenFMODVolumeTestAccess::Count(High), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODVolumeInvalidOverlapTest, "Limen.FMOD.Volumes.InvalidOverlap",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenFMODVolumeInvalidOverlapTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	auto* Volume = World->SpawnActor<ALimenFMODAudioVolume>();
	auto* Actor = World->SpawnActor<AActor>();
	if (!TestNotNull(TEXT("Volume"), Volume) || !TestNotNull(TEXT("Actor"), Actor)) { return false; }
	FLimenFMODVolumeTestAccess::AddInvalid(Volume);
	TestEqual(TEXT("Fixture contains an expired overlap"), FLimenFMODVolumeTestAccess::Count(Volume), 1);
	// No event is assigned: these exercise control flow, not audible playback.
	FLimenFMODVolumeTestAccess::Enter(Volume, Actor);
	TestEqual(TEXT("Playback path prunes expired weak references"), FLimenFMODVolumeTestAccess::Count(Volume), 0);
	FLimenFMODVolumeTestAccess::AddInvalid(Volume);
	FLimenFMODVolumeTestAccess::Leave(Volume, Actor);
	TestEqual(TEXT("Fallback path prunes expired weak references"), FLimenFMODVolumeTestAccess::Count(Volume), 0);
	return true;
}

#endif