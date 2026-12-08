// Copyright Face Software. All Rights Reserved.

// Automation test for ULimenGameInstance::GetGameInstance: null-world safety and type isolation
// between unrelated, base and Limen game instances.

#if WITH_DEV_AUTOMATION_TESTS

#include "GameInstances/LimenGameInstance.h"
#include "Engine/Engine.h"
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"

/**
 * @brief Verifies lookup behavior for missing worlds, unrelated instances and matching Limen instances.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGameInstanceLookupTest, "Limen.GameInstance.ContextAndTypeIsolation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/**
 * @brief Exercises game-instance lookup safety and type filtering.
 * @param Parameters Automation framework parameters (unused by this test).
 * @return True when the test setup completes; individual assertions report lookup failures.
 */
bool FLimenGameInstanceLookupTest::RunTest(const FString& Parameters)
{
	TestNull(TEXT("Missing world is safe"), ULimenGameInstance::GetGameInstance(nullptr));
	/** @brief Temporary game world used to exercise game-instance lookup. */
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Test world"), World)) { return false; }
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	TestNull(TEXT("World without instance returns no instance"), ULimenGameInstance::GetGameInstance(World));
	/** @brief Base game instance used to verify typed lookup identity and class rejection. */
	TStrongObjectPtr<UGameInstance> Base(NewObject<UGameInstance>(GEngine));
	World->SetGameInstance(Base.Get());
	TestNull(TEXT("Unrelated game instance is not cast to Limen"), ULimenGameInstance::GetGameInstance(World));
	TestTrue(TEXT("Templated base lookup preserves identity"), ULimenGameInstance::GetGameInstance<UGameInstance>(World) == Base.Get());
	/** @brief Limen game instance used to verify successful Limen-specific lookup. */
	TStrongObjectPtr<ULimenGameInstance> Limen(NewObject<ULimenGameInstance>(GEngine));
	World->SetGameInstance(Limen.Get());
	TestTrue(TEXT("Matching instance is returned by identity"), ULimenGameInstance::GetGameInstance(World) == Limen.Get());
	World->SetGameInstance(nullptr);
	World->DestroyWorld(false);
	GEngine->DestroyWorldContext(World);
	return true;
}

#endif