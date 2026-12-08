#include "GameState/LimenGameStateBase.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"

/** Verifies player-registry lifecycle behavior directly on the base game state. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGameStateRegistryTest,
	"Limen.GameFramework.PlayerRegistry.Lifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Exercises duplicate, valid, removed, and null player-state registry entries. */
bool FLimenGameStateRegistryTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Test world"), World)) return false;
	ALimenGameStateBase* State = World->SpawnActor<ALimenGameStateBase>();
	APlayerState* First = World->SpawnActor<APlayerState>();
	APlayerState* Second = World->SpawnActor<APlayerState>();
	if (TestNotNull(TEXT("Game state"), State) && TestNotNull(TEXT("First player"), First)
		&& TestNotNull(TEXT("Second player"), Second))
	{
		State->AddPlayerToPlayerList(First);
		State->AddPlayerToPlayerList(First);
		TestEqual(TEXT("Duplicate registration is idempotent"), State->GetPlayerList().Num(), 1);
		State->AddPlayerToPlayerList(Second);
		TestEqual(TEXT("Distinct players registered"), State->GetPlayerList().Num(), 2);
		State->RemovePlayerFromPlayerList(First);
		TestEqual(TEXT("Removal refreshes public registry immediately"), State->GetPlayerList().Num(), 1);
		TestFalse(TEXT("Removed player is not cached"), State->GetPlayerList().Contains(First));
		TestTrue(TEXT("Other player retained"), State->GetPlayerList().Contains(Second));
		State->RemovePlayerFromPlayerList(First);
		State->RemovePlayerFromPlayerList(Second);
		TestTrue(TEXT("Removing last player empties public registry"), State->GetPlayerList().IsEmpty());
		State->AddPlayerToPlayerList(nullptr);
		TestTrue(TEXT("Null player is rejected"), State->GetPlayerList().IsEmpty());
	}
	World->DestroyWorld(false);
	return true;
}

#endif