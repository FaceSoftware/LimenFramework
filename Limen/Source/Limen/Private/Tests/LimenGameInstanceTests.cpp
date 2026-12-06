// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "GameInstances/LimenGameInstance.h"
#include "Engine/Engine.h"
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGameInstanceLookupTest, "Limen.GameInstance.ContextAndTypeIsolation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenGameInstanceLookupTest::RunTest(const FString& Parameters)
{
	TestNull(TEXT("Missing world is safe"), ULimenGameInstance::GetGameInstance(nullptr));
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Test world"), World)) { return false; }
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	TestNull(TEXT("World without instance returns no instance"), ULimenGameInstance::GetGameInstance(World));
	TStrongObjectPtr<UGameInstance> Base(NewObject<UGameInstance>(GEngine));
	World->SetGameInstance(Base.Get());
	TestNull(TEXT("Unrelated game instance is not cast to Limen"), ULimenGameInstance::GetGameInstance(World));
	TestTrue(TEXT("Templated base lookup preserves identity"), ULimenGameInstance::GetGameInstance<UGameInstance>(World) == Base.Get());
	TStrongObjectPtr<ULimenGameInstance> Limen(NewObject<ULimenGameInstance>(GEngine));
	World->SetGameInstance(Limen.Get());
	TestTrue(TEXT("Matching instance is returned by identity"), ULimenGameInstance::GetGameInstance(World) == Limen.Get());
	World->SetGameInstance(nullptr);
	World->DestroyWorld(false);
	GEngine->DestroyWorldContext(World);
	return true;
}

#endif