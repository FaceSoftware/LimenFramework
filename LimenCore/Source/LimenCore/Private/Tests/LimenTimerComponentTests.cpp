// Copyright FaceSoftware. All rights reserved.

/** @brief Automation tests for ULimenTimerComponent lifecycle and client-side BeginPlay behavior. */
#if WITH_DEV_AUTOMATION_TESTS

#include "Components/LimenTimerComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"

/** @brief Verifies timer start/stop/reset state transitions and elapsed time tracking. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTimerLifecycleTest, "Limen.Core.Timer.Lifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenTimerLifecycleTest::RunTest(const FString& Parameters)
{
	const UWorld::InitializationValues Values = UWorld::InitializationValues()
		.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
		.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
	AActor* Owner = World->SpawnActor<AActor>();
	ULimenTimerComponent* Timer = NewObject<ULimenTimerComponent>(Owner);
	Owner->AddInstanceComponent(Timer);
	Timer->RegisterComponent();

	TestTrue(TEXT("New timer has no start time"), Timer->GetStartTime() == ULimenTimerComponent::InvalidTime);
	TestFalse(TEXT("New timer is inactive"), Timer->IsTimerActive());
	TestTrue(TEXT("New timer has zero elapsed time"), Timer->GetCurrentTime().IsZero());
	Timer->StartTimer();
	TestTrue(TEXT("Started timer is active"), Timer->IsTimerActive());
	TestTrue(TEXT("Started timer has a valid start time"), Timer->GetStartTime() != ULimenTimerComponent::InvalidTime);
	Timer->StopTimer();
	TestFalse(TEXT("Stopped timer is inactive"), Timer->IsTimerActive());
	TestTrue(TEXT("Stopped duration is nonnegative"), Timer->GetCurrentTime() >= FTimespan::Zero());
	Timer->StartTimer();
	TestTrue(TEXT("Restart clears the previous stop time"), Timer->IsTimerActive());
	Timer->ResetTimer();
	TestFalse(TEXT("Reset timer is inactive"), Timer->IsTimerActive());
	TestTrue(TEXT("Reset clears start time"), Timer->GetStartTime() == ULimenTimerComponent::InvalidTime);
	TestTrue(TEXT("Reset clears elapsed time"), Timer->GetCurrentTime().IsZero());

	World->DestroyWorld(false);
	return true;
}

/** @brief Verifies that a simulated-proxy owner can begin play without authority and keeps timer state. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTimerClientBeginPlayTest, "Limen.Core.Timer.ClientBeginPlay",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenTimerClientBeginPlayTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	World->InitializeActorsForPlay(FURL());
	AActor* Owner = World->SpawnActor<AActor>();
	ULimenTimerComponent* Timer = NewObject<ULimenTimerComponent>(Owner);
	Owner->AddInstanceComponent(Timer);
	Timer->RegisterComponent();
	Timer->StartTimer();
	const FDateTime ReplicatedStart = Timer->GetStartTime();
	Owner->SetRole(ROLE_SimulatedProxy);
	Owner->DispatchBeginPlay();
	TestTrue(TEXT("Client component begins play without authority"), Timer->HasBegunPlay());
	TestTrue(TEXT("Client BeginPlay preserves received timer state"), Timer->GetStartTime() == ReplicatedStart);
	TestTrue(TEXT("Client timer remains active"), Timer->IsTimerActive());
	World->DestroyWorld(false);
	return true;
}

#endif