// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "LimenSaveFailureTestTypes.h"
#include "LimenSaveTestFlags.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SaveData/LimenGameSaveData.h"
#include "Subsystems/LimenSaveSubsystem.h"
#include "UObject/StrongObjectPtr.h"

namespace
{

bool GetRestartSlot(FAutomationTestBase* Test, FString& Slot)
{
	FString Id;
	FGuid Guid;
	if (!FParse::Value(FCommandLine::Get(), TEXT("LimenPersistenceId="), Id) ||
		!FGuid::ParseExact(Id, EGuidFormats::Digits, Guid))
	{
		Test->AddError(TEXT("Supply -LimenPersistenceId=<32 digit GUID> and run Write, Read, Delete in separate editor processes."));
		return false;
	}
	Slot = TEXT("LimenRestartAutomation_") + Guid.ToString(EGuidFormats::Digits);
	return true;
}

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSaveRestartWriteTest, "LimenIntegration.Persistence.Write",
	LIMEN_SAVES_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenSaveRestartWriteTest::RunTest(const FString& Parameters)
{
	FString Slot;
	if (!GetRestartSlot(this, Slot)) { return false; }
	if (!TestFalse(TEXT("Writer never overwrites an existing slot"), UGameplayStatics::DoesSaveGameExist(Slot, 0))) { return false; }
	TStrongObjectPtr<UGameInstance> Instance(NewObject<UGameInstance>());
	TStrongObjectPtr<ULimenSaveSubsystem> Subsystem(NewObject<ULimenSaveSubsystem>(Instance.Get()));
	TStrongObjectPtr<ULimenGameSaveData> Data(NewObject<ULimenGameSaveData>());
	TStrongObjectPtr<ULimenSaveFailureTestHandler> Handler(NewObject<ULimenSaveFailureTestHandler>());
	Handler->Value = -173;
	Data->GameLevelIndex = 4107;
	Data->StoredSaveHandlers.Emplace(Handler.Get());
	Data->AddObjectSaveData(Handler.Get());
	TestTrue(TEXT("Writer persists populated save"), Subsystem->SaveData(Data.Get(), Slot));
	TestTrue(TEXT("Slot exists before writer process exits"), UGameplayStatics::DoesSaveGameExist(Slot, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSaveRestartReadTest, "LimenIntegration.Persistence.Read",
	LIMEN_SAVES_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenSaveRestartReadTest::RunTest(const FString& Parameters)
{
	FString Slot;
	if (!GetRestartSlot(this, Slot)) { return false; }
	TStrongObjectPtr<UGameInstance> Instance(NewObject<UGameInstance>());
	TStrongObjectPtr<ULimenSaveSubsystem> Subsystem(NewObject<ULimenSaveSubsystem>(Instance.Get()));
	TStrongObjectPtr<ULimenGameSaveData> Data(Subsystem->LoadData<ULimenGameSaveData>(Slot));
	if (!TestNotNull(TEXT("Fresh process reads previous process save"), Data.Get())) { return false; }
	TestEqual(TEXT("Level persists across restart"), Data->GameLevelIndex, 4107);
	if (TestEqual(TEXT("Handler record persists across restart"), Data->StoredSaveHandlers.Num(), 1))
	{
		TStrongObjectPtr<ULimenSaveFailureTestHandler> Handler(NewObject<ULimenSaveFailureTestHandler>());
		TestTrue(TEXT("Handler class path resolves in fresh process"), Data->StoredSaveHandlers[0].GetObjectClass().ResolveClass() == Handler->GetClass());
		TestTrue(TEXT("Handler payload restores in fresh process"), Data->StoredSaveHandlers[0].LoadData(Handler.Get()));
		TestEqual(TEXT("Nested serialized value persists"), Handler->Value, -173);
		TestEqual(TEXT("Load completion delivered exactly once"), Handler->CompletedLoads, 1);
	}
	FObjectSaveData ObjectData;
	TestEqual(TEXT("Generic object record persists"), Data->GetObjectSaveDataCount(), 1u);
	if (TestTrue(TEXT("Generic object record can be retrieved"), Data->GetObjectSaveData(0, ObjectData)))
	{
		TStrongObjectPtr<ULimenSaveFailureTestHandler> Handler(NewObject<ULimenSaveFailureTestHandler>());
		TestTrue(TEXT("Generic record restores payload"), ObjectData.LoadData(Handler.Get()));
		TestEqual(TEXT("Generic record retains nested value"), Handler->Value, -173);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSaveRestartDeleteTest, "LimenIntegration.Persistence.Delete",
	LIMEN_SAVES_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenSaveRestartDeleteTest::RunTest(const FString& Parameters)
{
	FString Slot;
	if (!GetRestartSlot(this, Slot)) { return false; }
	if (!TestTrue(TEXT("Cleanup only deletes the explicitly supplied test slot"), UGameplayStatics::DoesSaveGameExist(Slot, 0))) { return false; }
	TestTrue(TEXT("Delete persisted test data"), UGameplayStatics::DeleteGameInSlot(Slot, 0));
	TestFalse(TEXT("Deleted data is absent"), UGameplayStatics::DoesSaveGameExist(Slot, 0));
	return true;
}

#endif