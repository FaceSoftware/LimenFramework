// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/BoxComponent.h"
#include "Components/LimenFMODStepAudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "FMODEvent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Managers/LimenFMODAudioVolume.h"
#include "LimenFMODVolumeTestAccess.h"
#include "Misc/ScopeExit.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "TimerManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODVolumeActorFilterTest, "Limen.FMOD.Volumes.ActorFilter",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenFMODVolumeActorFilterTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	ALimenFMODAudioVolume* Volume = World->SpawnActor<ALimenFMODAudioVolume>();
	AActor* Actor = World->SpawnActor<AActor>();
	ACharacter* Character = World->SpawnActor<ACharacter>();
	if (!TestNotNull(TEXT("Volume"), Volume) || !TestNotNull(TEXT("Actor"), Actor)
		|| !TestNotNull(TEXT("Character"), Character))
	{
		return false;
	}
	TestTrue(TEXT("Empty allow list accepts an actor"), FLimenFMODVolumeTestAccess::CanTrigger(Volume, Actor));
	TestTrue(TEXT("Empty allow list accepts a character"), FLimenFMODVolumeTestAccess::CanTrigger(Volume, Character));
	TestFalse(TEXT("Null is not a triggering actor even with an empty allow list"), FLimenFMODVolumeTestAccess::CanTrigger(Volume, nullptr));
	FLimenFMODVolumeTestAccess::RestrictToCharacters(Volume);
	TestTrue(TEXT("Explicitly allowed class can trigger"), FLimenFMODVolumeTestAccess::CanTrigger(Volume, Character));
	TestFalse(TEXT("Unlisted class cannot trigger"), FLimenFMODVolumeTestAccess::CanTrigger(Volume, Actor));
	TestFalse(TEXT("Null cannot trigger a restricted volume"), FLimenFMODVolumeTestAccess::CanTrigger(Volume, nullptr));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODVolumeOverlapTrackingTest, "Limen.FMOD.Volumes.OverlapTracking",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenFMODVolumeOverlapTrackingTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	ALimenFMODAudioVolume* Volume = World->SpawnActor<ALimenFMODAudioVolume>();
	ALimenFMODAudioVolume* Lower = World->SpawnActor<ALimenFMODAudioVolume>();
	ALimenFMODAudioVolume* Equal = World->SpawnActor<ALimenFMODAudioVolume>();
	ALimenFMODAudioVolume* Higher = World->SpawnActor<ALimenFMODAudioVolume>();
	if (!TestNotNull(TEXT("Volume"), Volume) || !TestNotNull(TEXT("Lower volume"), Lower)
		|| !TestNotNull(TEXT("Equal volume"), Equal) || !TestNotNull(TEXT("Higher volume"), Higher))
	{
		return false;
	}
	// Reject volume actors as playback triggers: these tests never ask FMOD to play an event.
	FLimenFMODVolumeTestAccess::RestrictToCharacters(Volume);
	FLimenFMODVolumeTestAccess::SetPriority(Volume, 1);
	FLimenFMODVolumeTestAccess::SetPriority(Lower, 0);
	FLimenFMODVolumeTestAccess::SetPriority(Equal, 1);
	FLimenFMODVolumeTestAccess::SetPriority(Higher, 2);
	FLimenFMODVolumeTestAccess::BeginOverlap(Volume, Equal);
	FLimenFMODVolumeTestAccess::BeginOverlap(Volume, Higher);
	TestEqual(TEXT("Equal and higher priorities are not fallback volumes"), FLimenFMODVolumeTestAccess::IntersectionCount(Volume), 0);
	FLimenFMODVolumeTestAccess::BeginOverlap(Volume, Lower);
	TestEqual(TEXT("Lower priority is tracked"), FLimenFMODVolumeTestAccess::IntersectionCount(Volume), 1);
	FLimenFMODVolumeTestAccess::BeginOverlap(Volume, Lower);
	TestEqual(TEXT("Repeated overlap notification does not duplicate a fallback volume"), FLimenFMODVolumeTestAccess::IntersectionCount(Volume), 1);
	FLimenFMODVolumeTestAccess::EndOverlap(Volume, Higher);
	TestEqual(TEXT("Untracked end overlap preserves the lower priority fallback"), FLimenFMODVolumeTestAccess::IntersectionCount(Volume), 1);
	FLimenFMODVolumeTestAccess::EndOverlap(Volume, Lower);
	TestEqual(TEXT("Leaving removes the fallback"), FLimenFMODVolumeTestAccess::IntersectionCount(Volume), 0);
	FLimenFMODVolumeTestAccess::EndOverlap(Volume, Lower);
	TestEqual(TEXT("Repeated end overlap remains empty"), FLimenFMODVolumeTestAccess::IntersectionCount(Volume), 0);
	FLimenFMODVolumeTestAccess::BeginOverlap(Volume, Lower);
	TestEqual(TEXT("Re-entry tracks the volume again"), FLimenFMODVolumeTestAccess::IntersectionCount(Volume), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODStepDistanceTest, "Limen.FMOD.Steps.Distance",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenFMODStepDistanceTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	ACharacter* Character = World->SpawnActor<ACharacter>();
	if (!TestNotNull(TEXT("Character"), Character))
	{
		World->DestroyWorld(false);
		return false;
	}
	ULimenFMODStepAudioComponent* Component = NewObject<ULimenFMODStepAudioComponent>(Character);
	Component->MovementComponent = Character->GetCharacterMovement();
	Component->MovementComponent->CurrentFloor.bWalkableFloor = true;
	Component->DistanceBetweenSteps = 40.f;
	Component->LastBasedPosition = Component->MovementComponent->GetActorFeetLocationBased();
	for (int32 Index = 1; Index <= 4; ++Index)
	{
		Character->SetActorLocation(FVector(Index * 10.f, 0, 0));
		TestEqual(TEXT("Four ten-unit frames produce one forty-unit step"), Component->ShouldPlayStepAudio(), Index == 4);
	}
	TestFalse(TEXT("Stationary character does not step"), Component->ShouldPlayStepAudio());
	Character->SetActorLocation(FVector(90, 0, 0));
	TestTrue(TEXT("Long frame produces a step"), Component->ShouldPlayStepAudio());
	Character->SetActorLocation(FVector(120, 0, 0));
	TestTrue(TEXT("Overshoot carries into the next step"), Component->ShouldPlayStepAudio());
	Component->MovementComponent->CurrentFloor.bWalkableFloor = false;
	Character->SetActorLocation(FVector(220, 0, 0));
	TestFalse(TEXT("Airborne travel produces no footsteps"), Component->ShouldPlayStepAudio());
	Component->MovementComponent->CurrentFloor.bWalkableFloor = true;
	TestFalse(TEXT("Landing does not count airborne travel"), Component->ShouldPlayStepAudio());
	Component->DistanceBetweenSteps = 0.f;
	TestFalse(TEXT("Zero step spacing disables distance triggers"), Component->ShouldPlayStepAudio());
	Component->MovementComponent.Reset();
	TestFalse(TEXT("Missing movement component cannot step"), Component->ShouldPlayStepAudio());
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODStepActivationTest, "Limen.FMOD.Steps.Activation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenFMODStepActivationTest::RunTest(const FString& Parameters)
{
	ULimenFMODStepAudioComponent* Component = NewObject<ULimenFMODStepAudioComponent>();
	Component->Activate(true);
	TestTrue(TEXT("Activate enables component"), Component->IsActive());
	TestTrue(TEXT("Activate enables ticking"), Component->IsComponentTickEnabled());
	Component->Deactivate();
	TestFalse(TEXT("Deactivate disables component"), Component->IsActive());
	TestFalse(TEXT("Deactivate disables ticking"), Component->IsComponentTickEnabled());
	Component->Activate();
	TestTrue(TEXT("Component can reactivate"), Component->IsActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODMaterialLookupTest, "Limen.FMOD.Steps.MaterialLookup",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenFMODMaterialLookupTest::RunTest(const FString& Parameters)
{
	ULimenFMODStepAudioComponent* Component = NewObject<ULimenFMODStepAudioComponent>();
	UPhysicalMaterial* Material = NewObject<UPhysicalMaterial>();
	UFMODEvent* Event = NewObject<UFMODEvent>();
	FLimenFMODStepAudioData Data;
	Data.PhysicalMaterial = Material;
	Data.StepsAudio = Event;
	Component->SoundSettingsList.Add(Data);
	TestEqual(TEXT("Matching material finds event"), Component->FindFloorMaterialAudio(Material), Event);
	TestNull(TEXT("Unknown material has no event"), Component->FindFloorMaterialAudio(NewObject<UPhysicalMaterial>()));
	TestNull(TEXT("Null material has no event by default"), Component->FindFloorMaterialAudio(nullptr));
	Data.PhysicalMaterial.Reset();
	Component->SoundSettingsList.Add(Data);
	TestEqual(TEXT("Explicit null-material mapping is supported"), Component->FindFloorMaterialAudio(nullptr), Event);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODWorldLifecycleTest, "Limen.FMOD.WorldLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenFMODWorldLifecycleTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	ON_SCOPE_EXIT { GEngine->DestroyWorldContext(World); };
	World->InitializeActorsForPlay(FURL());
	ALimenFMODAmbientSound* Sound = World->SpawnActor<ALimenFMODAmbientSound>();
	if (!TestNotNull(TEXT("Ambient sound actor"), Sound))
	{
		World->DestroyWorld(false);
		return false;
	}
	ULimenFMODAudioComponent* Component = Sound->FindComponentByClass<ULimenFMODAudioComponent>();
	TestNotNull(TEXT("Ambient actor uses Limen audio component"), Component);
	TestTrue(TEXT("Actor is initialized before entering play"), Sound->IsActorInitialized());
	TestNull(TEXT("Fixture has no game mode"), World->GetAuthGameMode());
	Sound->DispatchBeginPlay();
	TestTrue(TEXT("Audio begins play without a Limen game mode"), Sound->HasActorBegunPlay());
	TestTrue(TEXT("Audio component begins play"), Component && Component->HasBegunPlay());
	Sound->RouteEndPlay(EEndPlayReason::Destroyed);
	TestFalse(TEXT("EndPlay tears down actor safely"), Sound->HasActorBegunPlay());
	TestFalse(TEXT("EndPlay tears down component safely"), Component && Component->HasBegunPlay());
	Sound->Destroy();
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODVolumeDeferredCollisionTest, "Limen.FMOD.Volumes.DeferredCollisionLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenFMODVolumeDeferredCollisionTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	ON_SCOPE_EXIT { GEngine->DestroyWorldContext(World); };
	World->InitializeActorsForPlay(FURL());
	ALimenFMODAudioVolume* LiveVolume = World->SpawnActor<ALimenFMODAudioVolume>();
	ALimenFMODAudioVolume* EndedVolume = World->SpawnActor<ALimenFMODAudioVolume>();
	if (!TestNotNull(TEXT("Live volume"), LiveVolume) || !TestNotNull(TEXT("Ended volume"), EndedVolume))
	{
		World->DestroyWorld(false);
		return false;
	}
	UBoxComponent* LiveBounds = LiveVolume->FindComponentByClass<UBoxComponent>();
	UBoxComponent* EndedBounds = EndedVolume->FindComponentByClass<UBoxComponent>();
	if (!TestNotNull(TEXT("Live volume bounds"), LiveBounds) || !TestNotNull(TEXT("Ended volume bounds"), EndedBounds))
	{
		World->DestroyWorld(false);
		return false;
	}
	LiveBounds->SetGenerateOverlapEvents(false);
	EndedBounds->SetGenerateOverlapEvents(false);
	LiveVolume->DispatchBeginPlay();
	EndedVolume->DispatchBeginPlay();
	TestTrue(TEXT("Live volume begins play"), LiveVolume->HasActorBegunPlay());
	TestTrue(TEXT("Second volume begins play before teardown"), EndedVolume->HasActorBegunPlay());
	TestEqual(TEXT("Collision activation is deferred"), LiveBounds->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	EndedVolume->RouteEndPlay(EEndPlayReason::RemovedFromWorld);
	TestFalse(TEXT("Second volume has ended play before timers run"), EndedVolume->HasActorBegunPlay());
	World->GetTimerManager().Tick(0.1f);
	TestEqual(TEXT("Live volume enables query collision on the next tick"), LiveBounds->GetCollisionEnabled(), ECollisionEnabled::QueryOnly);
	TestEqual(TEXT("Ended volume cannot re-enable collision on the next tick"), EndedBounds->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	LiveVolume->RouteEndPlay(EEndPlayReason::Destroyed);
	LiveVolume->Destroy();
	EndedVolume->Destroy();
	World->DestroyWorld(false);
	return true;
}

#endif