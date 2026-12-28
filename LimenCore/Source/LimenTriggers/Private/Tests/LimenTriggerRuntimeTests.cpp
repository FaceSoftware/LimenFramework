// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenTriggerRuntimeTestTypes.h"
#include "Components/BoxComponent.h"
#include "Components/LimenNotificationComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTriggerRuntimeTest, "Limen.Core.Triggers.DelegateLifecycleAndMissingHUD",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
/** Verifies trigger delegate lifecycle and safe notification dispatch without a HUD. */
bool FLimenTriggerRuntimeTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	auto* Trigger = World->SpawnActor<ALimenTriggerRuntimeActor>();
	auto* Box = Trigger->GetCollisionComponent();
	auto* Pawn = World->SpawnActor<APawn>();
	auto* Controller = World->SpawnActor<ALimenTriggerRuntimeController>();
	Controller->Possess(Pawn);
	Box->OnComponentBeginOverlap.Broadcast(Box, Pawn, nullptr, 0, false, FHitResult());
	TestEqual(TEXT("No overlap subscription before BeginPlay"), Trigger->Begins, 0);
	Trigger->DispatchBeginPlay();
	TestTrue(TEXT("Fixture began play"), Trigger->HasActorBegunPlay());
	Box->OnComponentBeginOverlap.Broadcast(Box, nullptr, nullptr, 0, false, FHitResult());
	Box->OnComponentBeginOverlap.Broadcast(Box, Controller, nullptr, 0, false, FHitResult());
	auto* UnpossessedPawn = World->SpawnActor<APawn>();
	Box->OnComponentBeginOverlap.Broadcast(Box, UnpossessedPawn, nullptr, 0, false, FHitResult());
	Box->OnComponentBeginOverlap.Broadcast(Box, Pawn, nullptr, 0, false, FHitResult());
	TestEqual(TEXT("Missing actor, non-pawn, unpossessed pawn and missing HUD safely dispatch once each"), Trigger->Begins, 4);
	FActorSpawnParameters Spawn;
	Spawn.Owner = Controller;
	auto* Hud = World->SpawnActor<AHUD>(Spawn);
	Controller->SetTestHUD(Hud);
	Box->OnComponentBeginOverlap.Broadcast(Box, Pawn, nullptr, 0, false, FHitResult());
	TestEqual(TEXT("HUD without notification component is safe"), Trigger->Notifications, 0);
	auto* Notifications = NewObject<ULimenNotificationComponent>(Hud);
	Hud->AddInstanceComponent(Notifications);
	Notifications->RegisterComponent();
	Hud->DispatchBeginPlay();
	Notifications->OnNewNotification.AddDynamic(Trigger, &ALimenTriggerRuntimeActor::RecordNotification);
	Box->OnComponentBeginOverlap.Broadcast(Box, Pawn, nullptr, 0, false, FHitResult());
	TestEqual(TEXT("Configured overlap delivers exactly one notification"), Trigger->Notifications, 1);
	Box->OnComponentEndOverlap.Broadcast(Box, Pawn, nullptr, 0);
	Box->OnComponentHit.Broadcast(Box, Pawn, nullptr, FVector::ZeroVector, FHitResult());
	TestEqual(TEXT("End overlap dispatches"), Trigger->Ends, 1);
	TestEqual(TEXT("Hit dispatches"), Trigger->Hits, 1);
	const int32 Begins = Trigger->Begins;
	Trigger->Destroy();
	TestFalse(TEXT("Begin overlap delegate released on EndPlay"), Box->OnComponentBeginOverlap.IsBound());
	TestFalse(TEXT("End overlap delegate released on EndPlay"), Box->OnComponentEndOverlap.IsBound());
	TestFalse(TEXT("Hit delegate released on EndPlay"), Box->OnComponentHit.IsBound());
	Box->OnComponentBeginOverlap.Broadcast(Box, Pawn, nullptr, 0, false, FHitResult());
	Box->OnComponentEndOverlap.Broadcast(Box, Pawn, nullptr, 0);
	Box->OnComponentHit.Broadcast(Box, Pawn, nullptr, FVector::ZeroVector, FHitResult());
	TestEqual(TEXT("Teardown detaches begin overlap"), Trigger->Begins, Begins);
	TestEqual(TEXT("Teardown detaches end overlap"), Trigger->Ends, 1);
	TestEqual(TEXT("Teardown detaches hit"), Trigger->Hits, 1);
	TestEqual(TEXT("No notification after teardown"), Trigger->Notifications, 1);
	World->DestroyWorld(false);
	GEngine->DestroyWorldContext(World);
	return true;
}

#endif