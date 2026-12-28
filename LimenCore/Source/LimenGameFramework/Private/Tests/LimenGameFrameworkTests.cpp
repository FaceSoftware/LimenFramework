// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenGameFrameworkTestTypes.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"

namespace
{
	/** Creates and destroys a minimal game world for framework automation tests. */
	struct FGameFrameworkTestWorld
	{
		/** Test world initialized for actor spawning and play. */
		UWorld* World;

		/** Creates the test world and initializes its actors for play. */
		FGameFrameworkTestWorld()
		{
			const UWorld::InitializationValues Values = UWorld::InitializationValues()
				.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
				.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			World->InitializeActorsForPlay(FURL());
		}

		/** Destroys the test world. */
		~FGameFrameworkTestWorld() { World->DestroyWorld(false); }
	};
}

/** Verifies player registry membership, duplicate handling, and change notifications. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenPlayerRegistryTest, "Limen.GameFramework.PlayerRegistry.BasicMembership",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Exercises player registration and removal behavior in a test world. */
bool FLimenPlayerRegistryTest::RunTest(const FString& Parameters)
{
	FGameFrameworkTestWorld Context;
	ALimenTestRegistryGameState* State = Context.World->SpawnActor<ALimenTestRegistryGameState>();
	APlayerState* First = Context.World->SpawnActor<APlayerState>();
	APlayerState* Second = Context.World->SpawnActor<APlayerState>();
	State->AddPlayerToPlayerList(nullptr);
	TestEqual(TEXT("Null player is not registered"), State->GetPlayerList().Num(), 0);
	State->AddPlayerToPlayerList(First);
	State->AddPlayerToPlayerList(First);
	State->AddPlayerToPlayerList(Second);
	TestEqual(TEXT("Duplicate registration is idempotent"), State->GetPlayerList().Num(), 2);
	TestEqual(TEXT("Only real additions notify"), State->Changes, 2);
	State->RemovePlayerFromPlayerList(First);
	TestEqual(TEXT("Removal refreshes public list"), State->GetPlayerList().Num(), 1);
	TestFalse(TEXT("Removed player is absent"), State->GetPlayerList().Contains(First));
	TestTrue(TEXT("Other player is retained"), State->GetPlayerList().Contains(Second));
	TestEqual(TEXT("Removal notifies"), State->Changes, 3);
	State->RemovePlayerFromPlayerList(First);
	State->RemovePlayerFromPlayerList(nullptr);
	TestEqual(TEXT("Missing removal does not notify"), State->Changes, 3);
	State->RemovePlayerFromPlayerList(Second);
	TestTrue(TEXT("Last removal empties public list"), State->GetPlayerList().IsEmpty());
	TestEqual(TEXT("Last removal notifies"), State->Changes, 4);
	return true;
}

/** Verifies pawn delegate bindings follow pawn replacement and unpossession. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenPawnBindingLifecycleTest, "Limen.GameFramework.PawnBindingLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Exercises the controller's pawn-binding lifecycle in a test world. */
bool FLimenPawnBindingLifecycleTest::RunTest(const FString& Parameters)
{
	FGameFrameworkTestWorld Context;
	ALimenTestPossessionController* Controller = Context.World->SpawnActor<ALimenTestPossessionController>();
	APawn* First = Context.World->SpawnActor<APawn>();
	APawn* Second = Context.World->SpawnActor<APawn>();
	Controller->SetPawn(First);
	TestEqual(TEXT("First pawn binds once"), Controller->Binds, 1);
	TestTrue(TEXT("First pawn is bound"), Controller->BoundPawn.Get() == First);
	Controller->SetPawn(Second);
	TestEqual(TEXT("Replacement unbinds previous pawn"), Controller->Unbinds, 1);
	TestEqual(TEXT("Replacement binds new pawn"), Controller->Binds, 2);
	TestTrue(TEXT("Only replacement remains bound"), Controller->BoundPawn.Get() == Second);
	Controller->SetPawn(nullptr);
	TestEqual(TEXT("Unpossession unbinds replacement"), Controller->Unbinds, 2);
	TestFalse(TEXT("Unpossession releases bound pawn"), Controller->BoundPawn.IsValid());
	TestNull(TEXT("Controller has no pawn"), Controller->GetPawn());
	Controller->SetPawn(nullptr);
	TestEqual(TEXT("Repeated unpossession does not unbind twice"), Controller->Unbinds, 2);
	TestEqual(TEXT("Unpossession never binds null"), Controller->Binds, 2);
	return true;
}

#endif