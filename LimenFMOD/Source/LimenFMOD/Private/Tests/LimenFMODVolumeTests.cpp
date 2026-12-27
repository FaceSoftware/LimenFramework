// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/BoxComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/WorldSettings.h"
#include "Managers/LimenFMODAudioVolume.h"
#include "LimenFMODVolumeTestAccess.h"
#include "Misc/ScopeExit.h"
#include "TimerManager.h"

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODVolumeMultiComponentTest, "Limen.FMOD.Volumes.MultiComponentOverlap",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenFMODVolumeMultiComponentTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
	World->InitializeActorsForPlay(FURL());
	World->GetWorldSettings()->NotifyBeginPlay();
	auto* Volume = World->SpawnActor<ALimenFMODAudioVolume>();
	auto* Actor = World->SpawnActor<AActor>();
	if (!TestNotNull(TEXT("Volume"), Volume) || !TestNotNull(TEXT("Actor"), Actor)) { return false; }
	UBoxComponent* Bounds = Volume->FindComponentByClass<UBoxComponent>();
	if (!TestNotNull(TEXT("Volume bounds"), Bounds)) { return false; }
	// Activates the volume's deferred query collision.
	World->GetTimerManager().Tick(0.1f);

	const FVector Outside(1000, 0, 0);
	auto AddBody = [Actor, &Outside]()
	{
		UBoxComponent* Body = NewObject<UBoxComponent>(Actor);
		if (!Actor->GetRootComponent()) { Actor->SetRootComponent(Body); }
		Body->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
		Body->SetGenerateOverlapEvents(true);
		Body->SetRelativeLocation(Outside);
		Actor->AddInstanceComponent(Body);
		Body->RegisterComponent();
		return Body;
	};
	UBoxComponent* First = AddBody();
	UBoxComponent* Second = AddBody();

	First->SetWorldLocation(FVector::ZeroVector);
	Second->SetWorldLocation(FVector::ZeroVector);
	if (!TestTrue(TEXT("Real overlap is registered"), Bounds->IsOverlappingActor(Actor))) { return false; }
	TestEqual(TEXT("Two components track one actor"), FLimenFMODVolumeTestAccess::TriggeringCount(Volume), 1);
	First->SetWorldLocation(Outside);
	TestEqual(TEXT("Actor stays while another component is inside"), FLimenFMODVolumeTestAccess::TriggeringCount(Volume), 1);
	Second->SetWorldLocation(Outside);
	TestEqual(TEXT("Last component leaving removes the actor"), FLimenFMODVolumeTestAccess::TriggeringCount(Volume), 0);

	First->SetWorldLocation(FVector::ZeroVector);
	Second->SetWorldLocation(FVector::ZeroVector);
	TestEqual(TEXT("Actor can re-enter"), FLimenFMODVolumeTestAccess::TriggeringCount(Volume), 1);
	Actor->Destroy();
	TestEqual(TEXT("Destroying an overlapping actor removes it"), FLimenFMODVolumeTestAccess::TriggeringCount(Volume), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODVolumeSuppressionTest, "Limen.FMOD.Volumes.Suppression",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenFMODVolumeSuppressionTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	auto* Actor = World->SpawnActor<AActor>();
	if (!TestNotNull(TEXT("Actor"), Actor)) { return false; }
	for (const bool bHigherRegistersFirst : {true, false})
	{
		auto* High = World->SpawnActor<ALimenFMODAudioVolume>();
		auto* Low = World->SpawnActor<ALimenFMODAudioVolume>();
		if (!TestNotNull(TEXT("High volume"), High) || !TestNotNull(TEXT("Low volume"), Low)) { return false; }
		FLimenFMODVolumeTestAccess::SetPriority(High, 10);
		FLimenFMODVolumeTestAccess::Enter(High, Actor);
		FLimenFMODVolumeTestAccess::Enter(Low, Actor);
		TestFalse(TEXT("Volumes that do not intersect do not suppress"), FLimenFMODVolumeTestAccess::IsSuppressed(Low));
		FLimenFMODVolumeTestAccess::Enter(bHigherRegistersFirst ? High : Low, bHigherRegistersFirst ? Low : High);
		FLimenFMODVolumeTestAccess::Enter(bHigherRegistersFirst ? Low : High, bHigherRegistersFirst ? High : Low);
		TestTrue(TEXT("Occupied higher volume suppresses the lower one"), FLimenFMODVolumeTestAccess::IsSuppressed(Low));
		TestFalse(TEXT("Lower volume cannot suppress the higher one"), FLimenFMODVolumeTestAccess::IsSuppressed(High));
		TestEqual(TEXT("Higher volumes are not fallback volumes"), FLimenFMODVolumeTestAccess::Count(Low), 0);
		TestEqual(TEXT("Suppressed volume still records the actor"), FLimenFMODVolumeTestAccess::TriggeringCount(Low), 1);
		FLimenFMODVolumeTestAccess::Leave(High, Actor);
		TestFalse(TEXT("Empty higher volume does not suppress"), FLimenFMODVolumeTestAccess::IsSuppressed(Low));
		FLimenFMODVolumeTestAccess::Enter(High, Actor);
		TestTrue(TEXT("Re-entering the higher volume suppresses again"), FLimenFMODVolumeTestAccess::IsSuppressed(Low));
		FLimenFMODVolumeTestAccess::Leave(Low, High);
		TestFalse(TEXT("Separated volumes no longer suppress"), FLimenFMODVolumeTestAccess::IsSuppressed(Low));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODVolumeSelfTriggerTest, "Limen.FMOD.Volumes.VolumesDoNotTrigger",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenFMODVolumeSelfTriggerTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	auto* High = World->SpawnActor<ALimenFMODAudioVolume>();
	auto* Low = World->SpawnActor<ALimenFMODAudioVolume>();
	if (!TestNotNull(TEXT("High volume"), High) || !TestNotNull(TEXT("Low volume"), Low)) { return false; }
	FLimenFMODVolumeTestAccess::SetPriority(High, 10);
	FLimenFMODVolumeTestAccess::Enter(High, Low);
	FLimenFMODVolumeTestAccess::Enter(Low, High);
	TestEqual(TEXT("Higher volume records no triggering actor"), FLimenFMODVolumeTestAccess::TriggeringCount(High), 0);
	TestEqual(TEXT("Lower volume records no triggering actor"), FLimenFMODVolumeTestAccess::TriggeringCount(Low), 0);
	TestEqual(TEXT("Priority tracking still records the lower volume"), FLimenFMODVolumeTestAccess::Count(High), 1);
	FLimenFMODVolumeTestAccess::Allow(High, ALimenFMODAudioVolume::StaticClass());
	TestTrue(TEXT("Explicitly listed volume class can trigger"), FLimenFMODVolumeTestAccess::CanTrigger(High, Low));
	return true;
}

#endif