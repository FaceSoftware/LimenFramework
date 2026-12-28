// Copyright Face Software. All Rights Reserved.

#include "LimenWorldSaveTestTypes.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

ALimenWorldSaveTestActor::ALimenWorldSaveTestActor()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

bool ULimenWorldSaveTestHandler::SaveDataFrom(UWorld* World)
{
	if (!Super::SaveDataFrom(World)) { return false; }
	Actors.Reset();
	for (TActorIterator<ALimenWorldSaveTestActor> It(World); It; ++It) { Actors.Emplace(*It); }
	return Actors.Num() == 1;
}

bool ULimenWorldSaveTestHandler::LoadDataTo(UWorld* World)
{
	if (!Super::LoadDataTo(World) || Actors.Num() != 1) { return false; }
	for (FActorSaveData& Record : Actors)
	{
		if (!Record.IsValid()) { return false; }
		AActor* Actor = World->SpawnActor<AActor>(Record.GetActorClass(), Record.GetActorTransform());
		if (!Actor) { return false; }
		Record.LoadData(Actor);
	}
	return true;
}

#if WITH_DEV_AUTOMATION_TESTS

#include "Developer/LimenGameSavesDeveloperSettings.h"
#include "Developer/LimenThreadPoolDeveloperSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "LimenSaveTestFlags.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "SaveData/LimenGameSaveData.h"
#include "Subsystems/LimenGameSaveSubsystem.h"
#include "Subsystems/LimenSaveSubsystem.h"
#include "Subsystems/LimenThreadPoolSubsystem.h"
#include "UObject/StrongObjectPtr.h"

namespace LimenWorldSaveTests
{
const FString Slot = TEXT("GameSaves/GameSlot01");

bool Prerequisites(FAutomationTestBase* Test, FString& RunId)
{
	FGuid Guid;
	if (!GEngine || !FParse::Param(FCommandLine::Get(), TEXT("LimenAllowGameSlotAutomation")) ||
		!FParse::Value(FCommandLine::Get(), TEXT("LimenPersistenceId="), RunId) || !FGuid::ParseExact(RunId, EGuidFormats::Digits, Guid))
	{
		Test->AddError(TEXT("Requires disposable Saved profile, -LimenAllowGameSlotAutomation and -LimenPersistenceId=<32 digit GUID>. Facade uses GameSaves/GameSlot01. Run World.Write, World.Read, World.Delete in separate processes."));
		return false;
	}
	FString UserDir;
	if (!FParse::Value(FCommandLine::Get(), TEXT("UserDir="), UserDir) || UserDir.IsEmpty() || FPaths::IsRelative(UserDir))
	{
		Test->AddError(TEXT("World persistence requires an absolute -UserDir=<new disposable directory>/LimenWorld_<LimenPersistenceId>. No game-slot access was attempted."));
		return false;
	}
	UserDir = FPaths::ConvertRelativePathToFull(UserDir);
	FPaths::NormalizeDirectoryName(UserDir);
	FString SavedDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
	FPaths::NormalizeDirectoryName(SavedDir);
	const FString ExpectedSavedDir = FPaths::Combine(UserDir, TEXT("Saved"));
	if (FPaths::GetCleanFilename(UserDir) != TEXT("LimenWorld_") + RunId ||
		!FPaths::IsSamePath(SavedDir, ExpectedSavedDir) ||
		FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Saved")), UserDir) ||
		FPaths::IsUnderDirectory(UserDir, FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Saved"))))
	{
		Test->AddError(FString::Printf(TEXT("Unsafe world-save profile: UserDir=%s ProjectSavedDir=%s. Require a dedicated LimenWorld_<LimenPersistenceId> directory outside project Saved, resolving exactly to <UserDir>/Saved (no -saveddirsuffix). No game-slot access was attempted."), *UserDir, *SavedDir));
		return false;
	}
	Test->AddInfo(FString::Printf(TEXT("Isolated world-save file: %s"), *FPaths::Combine(SavedDir, TEXT("SaveGames/GameSaves/GameSlot01.sav"))));
	return true;
}

bool OwnsSlot(const FString& RunId)
{
	TStrongObjectPtr<ULimenGameSaveData> Data(Cast<ULimenGameSaveData>(UGameplayStatics::LoadGameFromSlot(Slot, 0)));
	if (!Data.IsValid() || Data->StoredSaveHandlers.Num() != 1 ||
		Data->StoredSaveHandlers[0].GetObjectClass().ResolveClass() != ULimenWorldSaveTestHandler::StaticClass()) { return false; }
	TStrongObjectPtr<ULimenWorldSaveTestHandler> Handler(NewObject<ULimenWorldSaveTestHandler>());
	return Data->StoredSaveHandlers[0].LoadData(Handler.Get()) && Handler->Actors.Num() == 1 &&
		Handler->Actors[0].GetDeterministicId() == FName(*RunId);
}

class FWorldRoundTrip final : public IAutomationLatentCommand
{
public:
	FWorldRoundTrip(FAutomationTestBase* InTest, FString InRunId, bool bInWrite)
		: Test(InTest), RunId(MoveTemp(InRunId)), bWrite(bInWrite)
	{
		auto* Settings = GetMutableDefault<ULimenGameSavesDeveloperSettings>();
		OriginalHandlers = Settings->SaveHandlers;
		bOriginalAutoLoad = Settings->bAutoLoadGameOnBeginPlay;
		Settings->SaveHandlers = {ULimenWorldSaveTestHandler::StaticClass()};
		Settings->bAutoLoadGameOnBeginPlay = false;
		auto* ThreadSettings = GetMutableDefault<ULimenThreadPoolDeveloperSettings>();
		bOriginalUseThreadPool = ThreadSettings->bUseSubsystem;
		bOriginalAutoThreadCount = ThreadSettings->bAutoDetermineThreadCount;
		OriginalThreadCount = ThreadSettings->NumThreadsToUse;
		ThreadSettings->bUseSubsystem = true;
		ThreadSettings->bAutoDetermineThreadCount = false;
		ThreadSettings->NumThreadsToUse = 1;
	}

	virtual ~FWorldRoundTrip() override
	{
		if (Instance.IsValid())
		{
			UWorld* World = Instance->GetWorld();
			Instance->Shutdown();
			if (World) { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); }
		}
		auto* Settings = GetMutableDefault<ULimenGameSavesDeveloperSettings>();
		Settings->SaveHandlers = OriginalHandlers;
		Settings->bAutoLoadGameOnBeginPlay = bOriginalAutoLoad;
		auto* ThreadSettings = GetMutableDefault<ULimenThreadPoolDeveloperSettings>();
		ThreadSettings->bUseSubsystem = bOriginalUseThreadPool;
		ThreadSettings->bAutoDetermineThreadCount = bOriginalAutoThreadCount;
		ThreadSettings->NumThreadsToUse = OriginalThreadCount;
	}

	virtual bool Update() override
	{
		if (!Instance.IsValid())
		{
			if (!Test->TestTrue(TEXT("World fixture requires at least two logical cores for the real thread pool"),
				FPlatformMisc::NumberOfCoresIncludingHyperthreads() > 1)) { return true; }
			Instance.Reset(NewObject<UGameInstance>(GEngine));
			Instance->InitializeStandalone();
			UWorld* World = Instance->GetWorld();
			auto* Saves = Instance->GetSubsystem<ULimenGameSaveSubsystem>();
			if (!Test->TestNotNull(TEXT("Normal game-instance initialization creates save facade"), Saves) ||
				!Test->TestNotNull(TEXT("Normal game-instance initialization creates enabled thread pool"), Instance->GetSubsystem<ULimenThreadPoolSubsystem>()) ||
				!Test->TestNotNull(TEXT("Transient standalone world"), World)) { return true; }
			if (bWrite)
			{
				auto* Actor = World->SpawnActor<ALimenWorldSaveTestActor>();
				if (!Test->TestNotNull(TEXT("Transient save actor"), Actor)) { return true; }
				Actor->RunId = RunId;
				Actor->Value = -173;
				Actor->SetActorLocation(FVector(125, -60, 32));
				Saves->SaveCurrentGame(World);
				Deadline = FPlatformTime::Seconds() + 15.0;
				return false;
			}
			int32 LoadedCallbacks = 0;
			const FDelegateHandle Handle = Saves->OnGameDataLoaded.AddLambda([&LoadedCallbacks] { ++LoadedCallbacks; });
			Saves->LoadCurrentGame(World);
			Saves->OnGameDataLoaded.Remove(Handle);
			Test->TestTrue(TEXT("Facade reports data restored into new world"), Saves->HasLoadedGameData());
			Test->TestEqual(TEXT("Facade broadcasts one world-load completion"), LoadedCallbacks, 1);
			int32 Count = 0;
			for (TActorIterator<ALimenWorldSaveTestActor> It(World); It; ++It)
			{
				++Count;
				Test->TestEqual(TEXT("World actor belongs to writer process"), It->RunId, RunId);
				Test->TestEqual(TEXT("World actor gameplay payload restored"), It->Value, -173);
				Test->TestEqual(TEXT("World actor transform restored"), It->GetActorLocation(), FVector(125, -60, 32));
				Test->TestEqual(TEXT("Actor receives one load notification"), It->LoadedNotifications, 1);
			}
			Test->TestEqual(TEXT("Handler recreated exactly one actor"), Count, 1);
			return true;
		}
		auto* Backend = Instance->GetSubsystem<ULimenSaveSubsystem>();
		if (Backend && Backend->IsAsyncOperationInProgress() && FPlatformTime::Seconds() < Deadline) { return false; }
		Test->TestFalse(TEXT("World save completes before liveness timeout"), Backend && Backend->IsAsyncOperationInProgress());
		Test->TestTrue(TEXT("Facade persisted actual world handler and run ownership"), OwnsSlot(RunId));
		Test->AddInfo(TEXT("Writer shuts down the real game-instance subsystem graph and destroys its transient world; reader must run in a fresh process."));
		return true;
	}

private:
	FAutomationTestBase* Test;
	FString RunId;
	bool bWrite;
	bool bOriginalAutoLoad = false;
	bool bOriginalUseThreadPool = false;
	bool bOriginalAutoThreadCount = false;
	int32 OriginalThreadCount = 0;
	TArray<TSoftClassPtr<ULimenSavesHandler>> OriginalHandlers;
	TStrongObjectPtr<UGameInstance> Instance;
	double Deadline = 0.0;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWorldSaveWriteTest, "LimenIntegration.Persistence.World.Write",
	LIMEN_SAVES_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenWorldSaveWriteTest::RunTest(const FString& Parameters)
{
	FString RunId;
	if (!LimenWorldSaveTests::Prerequisites(this, RunId) ||
		!TestFalse(TEXT("Never overwrite an existing game slot"), UGameplayStatics::DoesSaveGameExist(LimenWorldSaveTests::Slot, 0))) { return false; }
	ADD_LATENT_AUTOMATION_COMMAND(LimenWorldSaveTests::FWorldRoundTrip(this, RunId, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWorldSaveReadTest, "LimenIntegration.Persistence.World.Read",
	LIMEN_SAVES_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenWorldSaveReadTest::RunTest(const FString& Parameters)
{
	FString RunId;
	if (!LimenWorldSaveTests::Prerequisites(this, RunId) ||
		!TestTrue(TEXT("Only read this run's world save"), LimenWorldSaveTests::OwnsSlot(RunId))) { return false; }
	ADD_LATENT_AUTOMATION_COMMAND(LimenWorldSaveTests::FWorldRoundTrip(this, RunId, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWorldSaveDeleteTest, "LimenIntegration.Persistence.World.Delete",
	LIMEN_SAVES_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenWorldSaveDeleteTest::RunTest(const FString& Parameters)
{
	FString RunId;
	if (!LimenWorldSaveTests::Prerequisites(this, RunId) ||
		!TestTrue(TEXT("Only delete this run's world save"), LimenWorldSaveTests::OwnsSlot(RunId))) { return false; }
	TestTrue(TEXT("Delete owned world save"), UGameplayStatics::DeleteGameInSlot(LimenWorldSaveTests::Slot, 0));
	return true;
}

#endif