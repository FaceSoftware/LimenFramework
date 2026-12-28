// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "LimenSaveFailureTestTypes.h"
#include "Engine/GameInstance.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "SaveData/LimenGameSaveData.h"
#include "Subsystems/LimenSaveSubsystem.h"

namespace
{

struct FLimenSaveTestState
{
	FString Slot = TEXT("LimenAutomation_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	TStrongObjectPtr<UGameInstance> Instance{NewObject<UGameInstance>()};
	TStrongObjectPtr<ULimenSaveSubsystem> Subsystem{NewObject<ULimenSaveSubsystem>(Instance.Get())};
	TStrongObjectPtr<ULimenGameSaveData> Data{NewObject<ULimenGameSaveData>()};
	int32 Callbacks = 0;
	int32 ExpectedCallbacks = 1;
	FString BlockedPath;
	bool bComplete = false;
	double Deadline = FPlatformTime::Seconds() + 15.0;

	~FLimenSaveTestState()
	{
		if (!BlockedPath.IsEmpty()) { IFileManager::Get().DeleteDirectory(*BlockedPath); }
		UGameplayStatics::DeleteGameInSlot(Slot, 0);
	}
};

class FLimenWaitForSave : public IAutomationLatentCommand
{
public:
	FLimenWaitForSave(FAutomationTestBase* InTest, TSharedRef<FLimenSaveTestState> InState)
		: Test(InTest), State(InState) {}

	virtual bool Update() override
	{
		if (!State->bComplete && FPlatformTime::Seconds() < State->Deadline) { return false; }
		Test->TestTrue(TEXT("Asynchronous operation finishes before deadline"), State->bComplete);
		Test->TestEqual(TEXT("Expected number of completion callbacks"), State->Callbacks, State->ExpectedCallbacks);
		Test->TestFalse(TEXT("No operation remains pending"), State->Subsystem->IsAsyncOperationInProgress());
		return true;
	}

private:
	FAutomationTestBase* Test;
	TSharedRef<FLimenSaveTestState> State;
};

struct FLimenSaveCompletionProbe
{
	TSharedRef<FLimenSaveTestState> State;
	~FLimenSaveCompletionProbe() { State->bComplete = true; }
};

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSaveDiskTest, "Limen.GameSaves.Persistence.DiskRoundTrip",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenSaveDiskTest::RunTest(const FString& Parameters)
{
	FLimenSaveTestState State;
	TestNull(TEXT("Missing slot returns no data"), State.Subsystem->LoadData(State.Slot));
	State.Data->GameLevelIndex = 12;
	TestTrue(TEXT("Save reaches disk"), State.Subsystem->SaveData(State.Data.Get(), State.Slot));
	State.Data->GameLevelIndex = 99;
	auto* Loaded = State.Subsystem->LoadData<ULimenGameSaveData>(State.Slot);
	if (TestNotNull(TEXT("Load restores concrete save class"), Loaded))
	{
		TestEqual(TEXT("Load reads disk rather than changed source"), Loaded->GameLevelIndex, 12);
	}
	TestFalse(TEXT("Null save is rejected"), State.Subsystem->SaveData(nullptr, State.Slot));
	Loaded = State.Subsystem->LoadData<ULimenGameSaveData>(State.Slot);
	if (TestNotNull(TEXT("Rejected save preserves previous data"), Loaded))
	{
		TestEqual(TEXT("Previous value survives rejected write"), Loaded->GameLevelIndex, 12);
	}
	TestTrue(TEXT("Overwrite succeeds"), State.Subsystem->SaveData(State.Data.Get(), State.Slot));
	Loaded = State.Subsystem->LoadData<ULimenGameSaveData>(State.Slot);
	if (TestNotNull(TEXT("Overwritten save loads"), Loaded))
	{
		TestEqual(TEXT("Overwrite persists new value"), Loaded->GameLevelIndex, 99);
	}
	TestTrue(TEXT("Delete succeeds"), UGameplayStatics::DeleteGameInSlot(State.Slot, 0));
	TestNull(TEXT("Deleted slot returns no data"), State.Subsystem->LoadData(State.Slot));
	TestTrue(TEXT("Unrelated SaveGame class can be stored"), UGameplayStatics::SaveGameToSlot(NewObject<ULimenUnrelatedSaveTestData>(), State.Slot, 0));
	TestNull(TEXT("Wrong save class is rejected"), State.Subsystem->LoadData(State.Slot));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSaveAsyncValidationTest, "Limen.GameSaves.Async.InvalidRequests",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenSaveAsyncValidationTest::RunTest(const FString& Parameters)
{
	auto State = MakeShared<FLimenSaveTestState>();
	const auto Saved = [State](const FString&, int32, bool) { ++State->Callbacks; };
	TestFalse(TEXT("Null save is rejected"), State->Subsystem->SaveDataAsync(nullptr, State->Slot, Saved));
	TestFalse(TEXT("Empty save slot is rejected"), State->Subsystem->SaveDataAsync(State->Data.Get(), TEXT(""), Saved));
	TestFalse(TEXT("None load slot is rejected"), State->Subsystem->LoadDataAsync(NAME_None,
		[State](const FString&, int32, ULimenSaveData*) { ++State->Callbacks; }));
	TestEqual(TEXT("Rejected requests do not invoke completion"), State->Callbacks, 0);
	TestFalse(TEXT("Rejected requests leave subsystem idle"), State->Subsystem->IsAsyncOperationInProgress());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSaveAsyncRoundTripTest, "Limen.GameSaves.Async.RoundTripAndOverlap",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenSaveAsyncRoundTripTest::RunTest(const FString& Parameters)
{
	auto State = MakeShared<FLimenSaveTestState>();
	State->ExpectedCallbacks = 2;
	State->Data->GameLevelIndex = 7;
	if (!TestTrue(TEXT("Previous save exists before overlap"), State->Subsystem->SaveData(State->Data.Get(), State->Slot))) { return false; }
	State->Data->GameLevelIndex = 42;
	TestTrue(TEXT("Async save starts"), State->Subsystem->SaveDataAsync(State->Data.Get(), State->Slot,
		[this, State](const FString& Slot, int32 User, bool bSuccess)
		{
			++State->Callbacks;
			TestTrue(TEXT("Save completion reports success"), bSuccess);
			TestEqual(TEXT("Save callback identifies slot"), Slot, State->Slot);
			TestEqual(TEXT("Save callback identifies user"), User, 0);
			TestFalse(TEXT("Save is idle before user callback"), State->Subsystem->IsAsyncOperationInProgress());
			TestTrue(TEXT("Callback can start next load"), State->Subsystem->LoadDataAsync(FName(*State->Slot),
				[this, State](const FString&, int32, ULimenSaveData* Data)
				{
					++State->Callbacks;
					State->bComplete = true;
					TestFalse(TEXT("Load is idle before user callback"), State->Subsystem->IsAsyncOperationInProgress());
					auto* Loaded = Cast<ULimenGameSaveData>(Data);
					if (TestNotNull(TEXT("Async load restores class"), Loaded))
					{
						TestEqual(TEXT("Async load restores data"), Loaded->GameLevelIndex, 42);
					}
				}));
			TestFalse(TEXT("Save is rejected while load is pending"), State->Subsystem->SaveDataAsync(State->Data.Get(), State->Slot,
				[this](const FString&, int32, bool) { AddError(TEXT("Save rejected during load invoked callback")); }));
			TestFalse(TEXT("Second load is rejected while load is pending"), State->Subsystem->LoadDataAsync(FName(*State->Slot),
				[this](const FString&, int32, ULimenSaveData*) { AddError(TEXT("Load rejected during load invoked callback")); }));
		}));
	TestTrue(TEXT("Save immediately marks subsystem busy"), State->Subsystem->IsAsyncOperationInProgress());
	TStrongObjectPtr<ULimenGameSaveData> Rejected(NewObject<ULimenGameSaveData>());
	Rejected->GameLevelIndex = 99;
	TestFalse(TEXT("Overlapping replacement save is rejected"), State->Subsystem->SaveDataAsync(Rejected.Get(), State->Slot,
		[this](const FString&, int32, bool) { AddError(TEXT("Rejected overlapping save invoked callback")); }));
	TestFalse(TEXT("Overlapping load is rejected"), State->Subsystem->LoadDataAsync(FName(*State->Slot),
		[this](const FString&, int32, ULimenSaveData*) { AddError(TEXT("Rejected overlapping load invoked callback")); }));
	ADD_LATENT_AUTOMATION_COMMAND(FLimenWaitForSave(this, State));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSaveAsyncMissingTest, "Limen.GameSaves.Async.MissingSlot",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenSaveAsyncMissingTest::RunTest(const FString& Parameters)
{
	auto State = MakeShared<FLimenSaveTestState>();
	TestTrue(TEXT("Missing-slot load is dispatched"), State->Subsystem->LoadDataAsync(FName(*State->Slot),
		[this, State](const FString& Slot, int32 User, ULimenSaveData* Data)
		{
			++State->Callbacks;
			State->bComplete = true;
			TestNull(TEXT("Missing slot completes with null"), Data);
			TestEqual(TEXT("Failure identifies requested slot"), Slot, State->Slot);
			TestFalse(TEXT("Failure clears busy state before callback"), State->Subsystem->IsAsyncOperationInProgress());
		}));
	ADD_LATENT_AUTOMATION_COMMAND(FLimenWaitForSave(this, State));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSaveAsyncTeardownTest, "Limen.GameSaves.Async.DeinitializeWhilePending",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenSaveAsyncTeardownTest::RunTest(const FString& Parameters)
{
	auto State = MakeShared<FLimenSaveTestState>();
	State->ExpectedCallbacks = 0;
	auto Probe = MakeShared<FLimenSaveCompletionProbe>(State);
	TestTrue(TEXT("Save starts before teardown"), State->Subsystem->SaveDataAsync(State->Data.Get(), State->Slot,
		[State, Probe](const FString&, int32, bool) { ++State->Callbacks; }));
	State->Subsystem->Deinitialize();
	TestFalse(TEXT("Teardown clears pending state"), State->Subsystem->IsAsyncOperationInProgress());
	TestFalse(TEXT("Deinitialized subsystem rejects new operations"), State->Subsystem->SaveDataAsync(State->Data.Get(), State->Slot,
		[State](const FString&, int32, bool) { ++State->Callbacks; }));
	ADD_LATENT_AUTOMATION_COMMAND(FLimenWaitForSave(this, State));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSaveAsyncWriteFailureTest, "Limen.GameSaves.Async.WriteFailure",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenSaveAsyncWriteFailureTest::RunTest(const FString& Parameters)
{
	auto State = MakeShared<FLimenSaveTestState>();
	State->BlockedPath = FPaths::ProjectSavedDir() / TEXT("SaveGames") / (State->Slot + TEXT(".sav"));
	if (!TestTrue(TEXT("Create isolated directory to block file creation"), IFileManager::Get().MakeDirectory(*State->BlockedPath, true)))
	{
		return false;
	}
	TestTrue(TEXT("Write attempt is dispatched"), State->Subsystem->SaveDataAsync(State->Data.Get(), State->Slot,
		[this, State](const FString& Slot, int32, bool bSuccess)
		{
			++State->Callbacks;
			State->bComplete = true;
			TestFalse(TEXT("File creation failure is reported"), bSuccess);
			TestFalse(TEXT("Failed write clears busy state before callback"), State->Subsystem->IsAsyncOperationInProgress());
			TestEqual(TEXT("Failure identifies requested slot"), Slot, State->Slot);
		}));
	ADD_LATENT_AUTOMATION_COMMAND(FLimenWaitForSave(this, State));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSaveRejectedOverwriteTest, "Limen.GameSaves.Async.RejectedOverwritePreservesPrevious",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenSaveRejectedOverwriteTest::RunTest(const FString& Parameters)
{
	auto State = MakeShared<FLimenSaveTestState>();
	State->Data->GameLevelIndex = 7;
	if (!TestTrue(TEXT("Seed previous disk save"), State->Subsystem->SaveData(State->Data.Get(), State->Slot))) { return false; }
	TestTrue(TEXT("Accepted load starts"), State->Subsystem->LoadDataAsync(FName(*State->Slot),
		[this, State](const FString& Slot, int32 User, ULimenSaveData* Data)
		{
			++State->Callbacks;
			State->bComplete = true;
			TestEqual(TEXT("Accepted load identifies previous slot"), Slot, State->Slot);
			TestEqual(TEXT("Accepted load identifies user"), User, 0);
			const auto* Loaded = Cast<ULimenGameSaveData>(Data);
			if (TestNotNull(TEXT("Previous save loaded"), Loaded)) { TestEqual(TEXT("Rejected overwrite cannot replace accepted load payload"), Loaded->GameLevelIndex, 7); }
			TStrongObjectPtr<ULimenGameSaveData> Persisted(State->Subsystem->LoadData<ULimenGameSaveData>(State->Slot));
			if (TestNotNull(TEXT("Previous save remains on disk"), Persisted.Get())) { TestEqual(TEXT("Rejected overwrite never touches previous disk data"), Persisted->GameLevelIndex, 7); }
		}));
	State->Data->GameLevelIndex = 99;
	TestFalse(TEXT("Busy load rejects overwrite"), State->Subsystem->SaveDataAsync(State->Data.Get(), State->Slot,
		[this](const FString&, int32, bool) { AddError(TEXT("Rejected overwrite invoked completion")); }));
	ADD_LATENT_AUTOMATION_COMMAND(FLimenWaitForSave(this, State));
	return true;
}

#endif