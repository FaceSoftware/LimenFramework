// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Developer/LimenLevelsDeveloperSettings.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

// Automation test: game level path lookup resolves full paths (not just asset names),
// rejects unconfigured paths and out-of-range indices, and never loads missing assets.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenLevelPathLookupTest, "Limen.Levels.Settings.PathLookup",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenLevelPathLookupTest::RunTest(const FString& Parameters)
{
	ULimenLevelsDeveloperSettings* Settings = GetMutableDefault<ULimenLevelsDeveloperSettings>();
	FArrayProperty* Property = FindFProperty<FArrayProperty>(Settings->GetClass(), TEXT("GameLevels"));
	if (!TestNotNull(TEXT("Game level configuration exists"), Property)) return false;
	TArray<TSoftObjectPtr<UWorld>>& Levels = *Property->ContainerPtrToValuePtr<TArray<TSoftObjectPtr<UWorld>>>(Settings);
	TGuardValue<TArray<TSoftObjectPtr<UWorld>>> Restore(Levels, TArray<TSoftObjectPtr<UWorld>>());
	const FSoftObjectPath First(TEXT("/Game/LimenTests/AreaA/Shared.Shared"));
	const FSoftObjectPath Second(TEXT("/Game/LimenTests/AreaB/Shared.Shared"));
	Levels.Add(TSoftObjectPtr<UWorld>(First));
	Levels.Add(TSoftObjectPtr<UWorld>(Second));
	TestEqual(TEXT("First full path resolves"), Settings->GetGameLevelIndex(First), 0);
	TestEqual(TEXT("Same asset name in another folder resolves independently"), Settings->GetGameLevelIndex(Second), 1);
	TestEqual(TEXT("Unconfigured path with matching asset name is not a game level"),
		Settings->GetGameLevelIndex(FSoftObjectPath(TEXT("/Game/LimenTests/AreaC/Shared.Shared"))), INDEX_NONE);
	TestFalse(TEXT("Negative index rejected"), Settings->IsGameLevelIndexValid(-1));
	TestTrue(TEXT("Last configured index accepted"), Settings->IsGameLevelIndexValid(1));
	TestFalse(TEXT("Past-end index rejected"), Settings->IsGameLevelIndexValid(2));
	TestTrue(TEXT("Lookup does not load missing assets"), Levels[1].IsPending());
	return true;
}

#endif