// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "LimenSaveFailureTestTypes.h"
#include "LimenSaveTestFlags.h"
#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"
#include "SaveData/LimenGameSaveData.h"
#include "Subsystems/LimenGameSaveSubsystem.h"
#include "Subsystems/LimenSaveSubsystem.h"
#include "UObject/UnrealType.h"

struct FLimenGameSaveTestAccess
{
	static ESaveState CompleteSave(ULimenGameSaveSubsystem* Subsystem, bool bSuccess)
	{
		Subsystem->DataSaved(TEXT("UnusedTestSlot"), 0, bSuccess);
		return Subsystem->CurrentSaveState;
	}

	static bool LoadHandlers(ULimenGameSaveSubsystem* Subsystem, ULimenGameSaveData* Data)
	{
		Subsystem->CurrentGameSaveData.Reset(Data);
		return Subsystem->InitializeHandlersForLoading();
	}

	static void BeginSave(ULimenGameSaveSubsystem* Subsystem, ULimenGameSaveData* Previous, ULimenGameSaveData* Candidate)
	{
		Subsystem->PreviousGameSaveData.Reset(Previous);
		Subsystem->CurrentGameSaveData.Reset(Candidate);
		Subsystem->bSaveInProgress = true;
	}
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSaveRecordFailureTest, "Limen.GameSaves.Failures.HandlerRecord",
	LIMEN_SAVES_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

bool FLimenSaveRecordFailureTest::RunTest(const FString& Parameters)
{
	auto* Source = NewObject<ULimenSaveFailureTestHandler>();
	FObjectSaveData Record(Source);
	auto* Loaded = NewObject<ULimenSaveFailureTestHandler>();
	Loaded->Value = 0;
	TestTrue(TEXT("Valid record loads"), Record.LoadData(Loaded));
	TestEqual(TEXT("Valid record restores payload"), Loaded->Value, 17);
	TestEqual(TEXT("Successful load notifies once"), Loaded->CompletedLoads, 1);

	FArrayProperty* BytesProperty = FindFProperty<FArrayProperty>(FObjectSaveData::StaticStruct(), TEXT("ByteData"));
	if (!TestNotNull(TEXT("Serialized payload property exists"), BytesProperty)) { return false; }
	FScriptArrayHelper Bytes(BytesProperty, BytesProperty->ContainerPtrToValuePtr<void>(&Record));
	Bytes.RemoveValues(Bytes.Num() - 1, 1);
	Loaded->CompletedLoads = 0;
	TestFalse(TEXT("Truncated record reports failure"), Record.LoadData(Loaded));
	TestEqual(TEXT("Failed record does not notify successful load"), Loaded->CompletedLoads, 0);
	TestFalse(TEXT("Null target is rejected"), Record.LoadData(nullptr));
	TestFalse(TEXT("Target without save interface is rejected"), Record.LoadData(NewObject<ULimenGameSaveData>()));
	TestFalse(TEXT("Missing record class is rejected"), FObjectSaveData().LoadData(Loaded));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGameSaveFailureStateTest, "Limen.GameSaves.Failures.SaveResult",
	LIMEN_SAVES_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenGameSaveFailureStateTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<UGameInstance> Instance(NewObject<UGameInstance>());
	auto* Subsystem = NewObject<ULimenGameSaveSubsystem>(Instance.Get());
	TestTrue(TEXT("Successful write reports success"), FLimenGameSaveTestAccess::CompleteSave(Subsystem, true) == ESaveState::SavingComplete);
	TestTrue(TEXT("Failed write reports failure"), FLimenGameSaveTestAccess::CompleteSave(Subsystem, false) == ESaveState::SavingFailed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGameSaveHandlerFailureTest, "Limen.GameSaves.Failures.TruncatedHandler",
	LIMEN_SAVES_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenGameSaveHandlerFailureTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<UGameInstance> Instance(NewObject<UGameInstance>());
	auto* Subsystem = NewObject<ULimenGameSaveSubsystem>(Instance.Get());
	auto* Data = NewObject<ULimenGameSaveData>();
	Data->StoredSaveHandlers.Emplace(NewObject<ULimenSaveFailureTestHandler>());
	FArrayProperty* BytesProperty = FindFProperty<FArrayProperty>(FObjectSaveData::StaticStruct(), TEXT("ByteData"));
	if (!TestNotNull(TEXT("Serialized payload property exists"), BytesProperty)) { return false; }
	FScriptArrayHelper Bytes(BytesProperty, BytesProperty->ContainerPtrToValuePtr<void>(&Data->StoredSaveHandlers[0]));
	Bytes.RemoveValues(Bytes.Num() - 1, 1);
	TestFalse(TEXT("Invalid handler archive aborts world restoration"), FLimenGameSaveTestAccess::LoadHandlers(Subsystem, Data));
	Data->StoredSaveHandlers.Empty();
	TestTrue(TEXT("No handlers is a valid save"), FLimenGameSaveTestAccess::LoadHandlers(Subsystem, Data));
	Data->StoredSaveHandlers.AddDefaulted();
	TestFalse(TEXT("Missing handler class is rejected without asserting"), FLimenGameSaveTestAccess::LoadHandlers(Subsystem, Data));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGameSaveRollbackTest, "Limen.GameSaves.Failures.PreservesPreviousData",
	LIMEN_SAVES_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenGameSaveRollbackTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<UGameInstance> Instance(NewObject<UGameInstance>());
	auto* Subsystem = NewObject<ULimenGameSaveSubsystem>(Instance.Get());
	TStrongObjectPtr<ULimenGameSaveData> Previous(NewObject<ULimenGameSaveData>());
	TStrongObjectPtr<ULimenGameSaveData> Candidate(NewObject<ULimenGameSaveData>());
	Previous->GameLevelIndex = 5;
	Candidate->GameLevelIndex = 9;
	FLimenGameSaveTestAccess::BeginSave(Subsystem, Previous.Get(), Candidate.Get());
	FLimenGameSaveTestAccess::CompleteSave(Subsystem, false);
	TestTrue(TEXT("Failed write restores last known good data"), Subsystem->GetCurrentGameSaveData() == Previous.Get());
	FLimenGameSaveTestAccess::BeginSave(Subsystem, Previous.Get(), Candidate.Get());
	FLimenGameSaveTestAccess::CompleteSave(Subsystem, true);
	TestTrue(TEXT("Successful write retains candidate data"), Subsystem->GetCurrentGameSaveData() == Candidate.Get());
	Subsystem->Deinitialize();
	TestTrue(TEXT("Late completion after deinitialize cannot change state"), FLimenGameSaveTestAccess::CompleteSave(Subsystem, false) == ESaveState::SavingComplete);
	return true;
}

#endif