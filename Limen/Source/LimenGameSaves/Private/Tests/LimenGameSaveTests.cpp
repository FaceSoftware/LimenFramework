// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "LimenSaveTestFlags.h"
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"
#include "SaveData/LimenGameSaveData.h"
#include "SavesHandlers/LimenSavesHandler.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGameSaveMemoryTest, "Limen.GameSaves.MemoryRoundTrip",
	LIMEN_SAVES_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

bool FLimenGameSaveMemoryTest::RunTest(const FString& Parameters)
{
	ULimenGameSaveData* Original = NewObject<ULimenGameSaveData>();
	Original->GameLevelIndex = 7;
	Original->StoredSaveHandlers.AddDefaulted(2);
	TArray<uint8> Bytes;
	if (!TestTrue(TEXT("Save serializes to memory"), UGameplayStatics::SaveGameToMemory(Original, Bytes)))
	{
		return false;
	}
	ULimenGameSaveData* Loaded = Cast<ULimenGameSaveData>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!TestNotNull(TEXT("Save restores its concrete class"), Loaded))
	{
		return false;
	}
	TestEqual(TEXT("Level index survives serialization"), Loaded->GameLevelIndex, 7);
	TestEqual(TEXT("Handler records survive serialization"), Loaded->StoredSaveHandlers.Num(), 2);
	TestTrue(TEXT("Load creates a separate object"), Loaded != Original);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSaveHandlerIdsTest, "Limen.GameSaves.HandlerIds",
	LIMEN_SAVES_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

bool FLimenSaveHandlerIdsTest::RunTest(const FString& Parameters)
{
	const ULimenSavesHandler* Handler = GetDefault<ULimenSavesHandler>();
	TArray<FActorSaveData> Data;
	TestFalse(TEXT("Empty list has no duplicate IDs"), Handler->DoesListContainDuplicatedDeterministicIds(Data));
	Data.AddDefaulted(2);
	AddExpectedError(TEXT("Actor save data missing DeterministicId: None"), EAutomationExpectedErrorFlags::Contains, 2);
	TestFalse(TEXT("Missing IDs are ignored, not reported as duplicates"), Handler->DoesListContainDuplicatedDeterministicIds(Data));
	FNameProperty* IdProperty = FindFProperty<FNameProperty>(FActorSaveData::StaticStruct(), TEXT("DeterministicId"));
	if (!TestNotNull(TEXT("Serialized deterministic ID property"), IdProperty))
	{
		return false;
	}
	IdProperty->SetPropertyValue_InContainer(&Data[0], TEXT("ActorA"));
	IdProperty->SetPropertyValue_InContainer(&Data[1], TEXT("ActorB"));
	TestFalse(TEXT("Distinct IDs are accepted"), Handler->DoesListContainDuplicatedDeterministicIds(Data));
	IdProperty->SetPropertyValue_InContainer(&Data[1], TEXT("ActorA"));
	AddExpectedError(TEXT("Duplicate DeterministicId found: ActorA"), EAutomationExpectedErrorFlags::Contains, 1);
	TestTrue(TEXT("Repeated IDs are rejected"), Handler->DoesListContainDuplicatedDeterministicIds(Data));
	TestTrue(TEXT("Handlers permit saving"), Handler->ShouldSaveData());
	TestTrue(TEXT("Handlers permit loading"), Handler->ShouldLoadData());
	return true;
}

#endif