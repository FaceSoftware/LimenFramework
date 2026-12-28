// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "LimenSaveFailureTestTypes.h"
#include "LimenSaveTestFlags.h"
#include "Engine/GameInstance.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "SaveData/LimenGameSaveData.h"
#include "Subsystems/LimenSaveSubsystem.h"
#include "UObject/StrongObjectPtr.h"

namespace LimenSaveWorkloads
{
struct FSlot
{
	FString Name = TEXT("LimenWorkload_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	bool bDelete = true;
	~FSlot() { if (bDelete) { UGameplayStatics::DeleteGameInSlot(Name, 0); } }
};

struct FCompletion
{
	int32 Calls = 0;
	bool bReleased = true;
	bool bSuccess = false;
};

struct FReleaseProbe
{
	explicit FReleaseProbe(TSharedRef<FCompletion> InCompletion) : Completion(InCompletion) {}
	TSharedRef<FCompletion> Completion;
	~FReleaseProbe() { Completion->bReleased = true; }
};

class FAsyncCycles final : public IAutomationLatentCommand
{
public:
	explicit FAsyncCycles(FAutomationTestBase* InTest) : Test(InTest) {}
	virtual ~FAsyncCycles() override
	{
		if (Subsystem.IsValid()) { Subsystem->Deinitialize(); }
		if (!Completion->bReleased)
		{
			Slot.bDelete = false;
			Test->AddWarning(TEXT("Pending platform I/O owns slot; leaving isolated artifact rather than racing cleanup: ") + Slot.Name);
		}
	}

	virtual bool Update() override
	{
		if (Stage == 0)
		{
			Subsystem.Reset(NewObject<ULimenSaveSubsystem>(Instance.Get()));
			Data->GameLevelIndex = Cycle + 100;
			Dispatch(false, false);
			Stage = 1;
			return false;
		}
		if (!Completion->bReleased)
		{
			if (FPlatformTime::Seconds() < Deadline) { return false; }
			Test->AddError(TEXT("Async workload exceeded 15s liveness timeout (not a latency budget)."));
			return true;
		}
		Test->TestEqual(TEXT("Accepted operation callback count; deinitialized operations suppress callbacks"), Completion->Calls, Stage == 3 ? 0 : 1);
		Test->TestFalse(TEXT("Completion leaves no busy operation"), Subsystem->IsAsyncOperationInProgress());
		if (Stage != 3 && !Test->TestTrue(TEXT("Accepted operation preserved cycle payload"), Completion->bSuccess)) { return true; }
		if (Stage == 1)
		{
			Dispatch(true, false);
			Stage = 2;
			return false;
		}
		if (Stage == 2)
		{
			Dispatch((Cycle % 2) != 0, true);
			Stage = 3;
			return false;
		}
		if (++Cycle < 32) { Stage = 0; return false; }
		Test->AddInfo(TEXT("32 cycles: 32 save/load round trips, 16 pending saves and 16 pending loads deinitialized; 96 engine delegates drained."));
		return true;
	}

private:
	void Dispatch(bool bLoad, bool bDeinitialize)
	{
		Completion = MakeShared<FCompletion>();
		Completion->bReleased = false;
		auto Probe = MakeShared<FReleaseProbe>(Completion);
		const auto Result = Completion;
		const int32 Expected = Data->GameLevelIndex;
		bool bAccepted = false;
		if (bLoad)
		{
			bAccepted = Subsystem->LoadDataAsync(FName(*Slot.Name), [Result, Probe, Expected](const FString&, int32, ULimenSaveData* Loaded)
			{
				++Result->Calls;
				const auto* Game = Cast<ULimenGameSaveData>(Loaded);
				Result->bSuccess = Game && Game->GameLevelIndex == Expected;
			});
		}
		else
		{
			bAccepted = Subsystem->SaveDataAsync(Data.Get(), Slot.Name, [Result, Probe](const FString&, int32, bool bSuccess)
			{
				++Result->Calls;
				Result->bSuccess = bSuccess;
			});
		}
		Test->TestTrue(TEXT("Workload dispatch accepted"), bAccepted);
		if (bDeinitialize)
		{
			Subsystem->Deinitialize();
			Test->TestFalse(TEXT("Deinitialized subsystem rejects save"), Subsystem->SaveDataAsync(Data.Get(), Slot.Name, {}));
			Test->TestFalse(TEXT("Deinitialized subsystem rejects load"), Subsystem->LoadDataAsync(FName(*Slot.Name), {}));
		}
		Deadline = FPlatformTime::Seconds() + 15.0;
	}

	FAutomationTestBase* Test;
	FSlot Slot;
	TStrongObjectPtr<UGameInstance> Instance{NewObject<UGameInstance>()};
	TStrongObjectPtr<ULimenSaveSubsystem> Subsystem;
	TStrongObjectPtr<ULimenGameSaveData> Data{NewObject<ULimenGameSaveData>()};
	TSharedRef<FCompletion> Completion = MakeShared<FCompletion>();
	int32 Cycle = 0;
	int32 Stage = 0;
	double Deadline = 0.0;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSaveScalingTest, "LimenPerformance.GameSaves.HandlerPayloadScaling",
	LIMEN_SAVES_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::PerfFilter)

bool FLimenSaveScalingTest::RunTest(const FString& Parameters)
{
	LimenSaveWorkloads::FSlot Slot;
	TStrongObjectPtr<UGameInstance> Instance(NewObject<UGameInstance>());
	TStrongObjectPtr<ULimenSaveSubsystem> Subsystem(NewObject<ULimenSaveSubsystem>(Instance.Get()));
	for (int32 Handlers : {1, 16, 64})
	{
		for (int32 PayloadBytes : {0, 1024, 65536})
		{
			TStrongObjectPtr<ULimenGameSaveData> Data(NewObject<ULimenGameSaveData>());
			TArray<TStrongObjectPtr<ULimenSaveWorkloadTestHandler>> HandlerObjects;
			for (int32 HandlerIndex = 0; HandlerIndex < Handlers; ++HandlerIndex)
			{
				ULimenSaveWorkloadTestHandler* Handler = NewObject<ULimenSaveWorkloadTestHandler>();
				HandlerObjects.Emplace(Handler);
				Handler->HandlerIndex = HandlerIndex;
				Handler->Payload.SetNum(PayloadBytes);
				for (int32 Index = 0; Index < PayloadBytes; ++Index) { Handler->Payload[Index] = static_cast<uint8>(Index * 31 + HandlerIndex + 17); }
			}
			const double CaptureStart = FPlatformTime::Seconds();
			for (const auto& Handler : HandlerObjects) { Data->StoredSaveHandlers.Emplace(Handler.Get()); }
			const double CaptureMs = (FPlatformTime::Seconds() - CaptureStart) * 1000.0;
			TArray<uint8> Bytes;
			if (!TestTrue(TEXT("Real save serializer succeeds"), UGameplayStatics::SaveGameToMemory(Data.Get(), Bytes))) { return false; }
			double SaveMs = 0.0;
			double LoadMs = 0.0;
			for (int32 Sample = 0; Sample < 3; ++Sample)
			{
				const double StartSave = FPlatformTime::Seconds();
				if (!TestTrue(TEXT("Measured disk save succeeds"), Subsystem->SaveData(Data.Get(), Slot.Name))) { return false; }
				SaveMs += (FPlatformTime::Seconds() - StartSave) * 1000.0;
				const double StartLoad = FPlatformTime::Seconds();
				TStrongObjectPtr<ULimenGameSaveData> Loaded(Subsystem->LoadData<ULimenGameSaveData>(Slot.Name));
				LoadMs += (FPlatformTime::Seconds() - StartLoad) * 1000.0;
				if (!TestNotNull(TEXT("Measured disk load succeeds"), Loaded.Get())) { return false; }
				if (!TestEqual(TEXT("Every handler persisted"), Loaded->StoredSaveHandlers.Num(), Handlers)) { return false; }
				for (int32 HandlerIndex = 0; HandlerIndex < Handlers; ++HandlerIndex)
				{
					TStrongObjectPtr<ULimenSaveWorkloadTestHandler> Restored(NewObject<ULimenSaveWorkloadTestHandler>());
					if (!TestTrue(TEXT("Measured record deserializes"), Loaded->StoredSaveHandlers[HandlerIndex].LoadData(Restored.Get())) ||
						!TestEqual(TEXT("Handler identity and order preserved"), Restored->HandlerIndex, HandlerIndex) ||
						!TestTrue(TEXT("All payload bytes match"), Restored->Payload == HandlerObjects[HandlerIndex]->Payload)) { return false; }
				}
			}
			AddInfo(FString::Printf(TEXT("handlers=%d payload_bytes_each=%d serialized_bytes=%d capture_ms=%.3f samples=3 mean_disk_save_ms=%.3f mean_disk_load_ms=%.3f"),
				Handlers, PayloadBytes, Bytes.Num(), CaptureMs, SaveMs / 3.0, LoadMs / 3.0));
		}
	}
	AddInfo(TEXT("Measurements only: warm-cache desktop backend; no user-supplied latency/size budgets, hardware baseline, or target payload distribution."));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSaveAsyncStressTest, "LimenStress.GameSaves.AsyncCyclesAndDeinitialize",
	LIMEN_SAVES_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::StressFilter)

bool FLimenSaveAsyncStressTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(LimenSaveWorkloads::FAsyncCycles(this));
	return true;
}

#endif