// Copyright Face Software. All Rights Reserved.


#include "Subsystems/LimenGameSaveSubsystem.h"

#include "Developer/LimenGameSavesDeveloperSettings.h"
#include "Developer/LimenLevelsDeveloperSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "SaveData/LimenGameSaveData.h"
#include "SavesHandlers/LimenSavesHandler.h"
#include "Subsystems/LimenLevelManagerSubsystem.h"
#include "Subsystems/LimenModalsSubsystem.h"
#include "Subsystems/LimenSaveSubsystem.h"
#include "Subsystems/SubsystemCollection.h"
#include "UMG/LimenGenericModalWidget.h"


const FString ULimenGameSaveSubsystem::GameSaveDataFolder = TEXT("GameSaves");
const FString ULimenGameSaveSubsystem::SaveDataName = TEXT("GameSlot01");

ULimenGameSaveSubsystem::ULimenGameSaveSubsystem()
{
	CurrentGameSaveData = nullptr;
	bHasLoadedGameData = false;
	bShouldLoadGameOnMapChange = false;
}

void ULimenGameSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	bIsDeinitialized = false;
	Collection.InitializeDependency(ULimenSaveSubsystem::StaticClass());

	SaveSubsystem = ULimenSaveSubsystem::Get(GetWorld());
	check(SaveSubsystem != nullptr);

	FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &ULimenGameSaveSubsystem::OnWorldActorsInitialized);
	FWorldDelegates::OnPostWorldInitialization.AddWeakLambda(this, [this] (UWorld* InitializedWorld, UWorld::InitializationValues)
	{
		if (InitializedWorld->GetGameInstance() == GetGameInstance()) { bHasLoadedGameData = false; }
	});

	// Testing aid: schedules a load for the first world of a PIE session only, never in standalone or packaged games.
	auto* Settings = GetDefault<ULimenGameSavesDeveloperSettings>();
	const FWorldContext* WorldContext = GetGameInstance()->GetWorldContext();
	bShouldLoadGameOnMapChange = Settings && Settings->bAutoLoadGameOnBeginPlay
		&& WorldContext && WorldContext->WorldType == EWorldType::PIE;

	LoadToCurrentSaveData();
}

void ULimenGameSaveSubsystem::Deinitialize()
{
	bIsDeinitialized = true;
	bSaveInProgress = false;
	PreviousGameSaveData.Reset();
	Super::Deinitialize();

	FWorldDelegates::OnWorldInitializedActors.RemoveAll(this);
	FWorldDelegates::OnPostWorldInitialization.RemoveAll(this);
}

void ULimenGameSaveSubsystem::SaveCurrentGame(UObject* Caller)
{
	World = GEngine->GetWorldFromContextObject(Caller, EGetWorldErrorMode::Assert);
	SaveCurrentGame(World.Get());
}

void ULimenGameSaveSubsystem::LoadCurrentGame(UObject* Caller)
{
	World = GEngine->GetWorldFromContextObject(Caller, EGetWorldErrorMode::Assert);
	LoadCurrentGame(World.Get());
}

void ULimenGameSaveSubsystem::SaveCurrentGame(UWorld* InWorld)
{
	if (bIsDeinitialized || bSaveInProgress || !SaveSubsystem.IsValid() || SaveSubsystem->IsAsyncOperationInProgress()) { return; }
	if (InWorld)
	{
		World = InWorld;
	}
	else
	{
		World = GetWorld();
	}
	check(IsValid(World.Get()));
	
	PreviousGameSaveData = CurrentGameSaveData;
	bSaveInProgress = true;

	CurrentGameSaveData = TStrongObjectPtr(NewObject<ULimenGameSaveData>());
	CurrentGameSaveData->GameLevelIndex = ULimenLevelsDeveloperSettings::GetGameLevelIndex(World.Get());

	if (!InitializeHandlersForSaving())
	{
		DataSaved(GameSaveDataFolder / SaveDataName, 0, false);
		return;
	}
	
	SaveToCurrentSaveData();
}

void ULimenGameSaveSubsystem::LoadCurrentGame(UWorld* InWorld)
{
	if (bIsDeinitialized || bSaveInProgress || !SaveSubsystem.IsValid() || SaveSubsystem->IsAsyncOperationInProgress()) { return; }
	if (InWorld)
	{
		World = InWorld;
	}
	else
	{
		World = GetWorld();
	}
	check(IsValid(World.Get()));

	LoadToCurrentSaveData();
	if (CurrentSaveState == ESaveState::LoadingFailed)
	{
		if (!DoesSavedDataExist()) { SaveCurrentGame(World.Get()); }
		return;
	}
	
	if (!InitializeHandlersForLoading())
	{
		CurrentSaveState = ESaveState::LoadingFailed;
		OnGameSaveStateChanged.Broadcast(CurrentSaveState);
		bHasLoadedGameData = false;
		ULimenModalsSubsystem* ModalsSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<ULimenModalsSubsystem>();
		if (!ModalsSubsystem) { return; }

		const ULimenGameSavesDeveloperSettings* Settings = GetDefault<ULimenGameSavesDeveloperSettings>();

		ULimenGenericModalWidget* Modal = ModalsSubsystem->DisplayConfirmationModal(Settings->LoadGameFailedModalParams);
		if (!Modal) { return; }

		Modal->OnModalResponseReceived.AddUObject(this, &ThisClass::FailedToLoadDataModalDismissed);
		return;
	}
	bHasLoadedGameData = true;
	OnGameDataLoaded.Broadcast();

	auto* Settings = GetDefault<ULimenGameSavesDeveloperSettings>();
	if (Settings && !Settings->bAutoLoadGameOnBeginPlay)
	{
		bShouldLoadGameOnMapChange = false;
	}
}

void ULimenGameSaveSubsystem::ScheduleGameLoadOnMapChange()
{
	bShouldLoadGameOnMapChange = true;
}

bool ULimenGameSaveSubsystem::HasLoadedGameData() const
{
	return bHasLoadedGameData;
}

bool ULimenGameSaveSubsystem::DoesSavedDataExist() const
{
	return UGameplayStatics::DoesSaveGameExist(GameSaveDataFolder / SaveDataName, 0);
}

void ULimenGameSaveSubsystem::DeleteGameSave()
{
	UGameplayStatics::DeleteGameInSlot(GameSaveDataFolder / SaveDataName, 0);
}

bool ULimenGameSaveSubsystem::ShouldSaveData() const
{
	return true;
}

bool ULimenGameSaveSubsystem::ShouldLoadData() const
{
	return true;
}

void ULimenGameSaveSubsystem::PreDataSaved()
{
}

void ULimenGameSaveSubsystem::PostDataSaved()
{
}

void ULimenGameSaveSubsystem::PreDataLoaded()
{
}

void ULimenGameSaveSubsystem::PostDataLoaded()
{
}

FName ULimenGameSaveSubsystem::GetUniqueDeterministicId() const
{
	return GetClass()->GetFName();
}

const ULimenGameSaveData* ULimenGameSaveSubsystem::GetCurrentGameSaveData() const
{
	return CurrentGameSaveData.Get();
}

bool ULimenGameSaveSubsystem::IsGameLoadScheduled() const
{
	return bShouldLoadGameOnMapChange;
}

void ULimenGameSaveSubsystem::DataSaved(const FString& SaveName, const int32 UserIndex, const bool bSuccess)
{
	if (bIsDeinitialized) { return; }
	if (!bSuccess && bSaveInProgress) { CurrentGameSaveData = PreviousGameSaveData; }
	PreviousGameSaveData.Reset();
	bSaveInProgress = false;
	CurrentSaveState = bSuccess ? ESaveState::SavingComplete : ESaveState::SavingFailed;
	OnGameSaveStateChanged.Broadcast(CurrentSaveState);
	if (!bSuccess) { DisplaySaveErrorModal(); }
}

void ULimenGameSaveSubsystem::SaveToCurrentSaveData()
{
	CurrentSaveState = ESaveState::Saving;
	OnGameSaveStateChanged.Broadcast(CurrentSaveState);

	TWeakObjectPtr<ULimenGameSaveSubsystem> WeakThis(this);
	if (!SaveSubsystem->SaveDataAsync(CurrentGameSaveData.Get(), GameSaveDataFolder / SaveDataName,
		[WeakThis] (const FString& SaveName, const int32 UserIndex, const bool bSuccess)
		{
			if (WeakThis.IsValid()) { WeakThis->DataSaved(SaveName, UserIndex, bSuccess); }
		}))
	{
		DataSaved(GameSaveDataFolder / SaveDataName, 0, false);
	}
}

void ULimenGameSaveSubsystem::LoadToCurrentSaveData()
{
	CurrentSaveState = ESaveState::Loading;
	OnGameSaveStateChanged.Broadcast(CurrentSaveState);

	auto* Loaded = SaveSubsystem->LoadData<ULimenGameSaveData>(GameSaveDataFolder / SaveDataName);
	if (Loaded) { CurrentGameSaveData.Reset(Loaded); }
	else { bHasLoadedGameData = false; }
	CurrentSaveState = Loaded ? ESaveState::LoadingComplete : ESaveState::LoadingFailed;
	OnGameSaveStateChanged.Broadcast(CurrentSaveState);
}

bool ULimenGameSaveSubsystem::InitializeHandlersForSaving()
{
	const ULimenGameSavesDeveloperSettings* Settings = GetDefault<ULimenGameSavesDeveloperSettings>();

	TArray<FObjectSaveData> HandlerData;
	HandlerData.Reserve(Settings->SaveHandlers.Num());

	for (auto& HandlerClass : Settings->SaveHandlers)
	{
		if (HandlerClass.IsNull()) { continue; }
		
		UClass* ResolvedClass = HandlerClass.LoadSynchronous();
		if (!ResolvedClass || ResolvedClass->HasAnyClassFlags(CLASS_Abstract)) { return false; }
		ULimenSavesHandler* Handler = NewObject<ULimenSavesHandler>(this, ResolvedClass);
		if (!Handler->SaveDataFrom(World.Get()))
		{
			Handler->ConditionalBeginDestroy();
			return false;
		}

		HandlerData.Push(FObjectSaveData(Handler));
		Handler->ConditionalBeginDestroy();
	}

	CurrentGameSaveData->StoredSaveHandlers = MoveTemp(HandlerData);
	return true;
}

bool ULimenGameSaveSubsystem::InitializeHandlersForLoading()
{
	for (FObjectSaveData& HandlerData : CurrentGameSaveData->StoredSaveHandlers)
	{
		if (HandlerData.GetObjectClass().IsNull()) { return false; }

		const UClass* HandlerClass = HandlerData.GetObjectClass().TryLoadClass<ULimenSavesHandler>();
		if (!HandlerClass || HandlerClass->HasAnyClassFlags(CLASS_Abstract)) return false;
		
		ULimenSavesHandler* Handler = NewObject<ULimenSavesHandler>(this, HandlerClass);
		if (!HandlerData.LoadData(Handler) || !Handler->LoadDataTo(World.Get()))
		{
			Handler->ConditionalBeginDestroy();
			return false;
		}

		Handler->ConditionalBeginDestroy();
	}

	return true;
}

void ULimenGameSaveSubsystem::OnWorldActorsInitialized(const FActorsInitializedParams& InitializationParams)
{
	if (!bIsDeinitialized && bShouldLoadGameOnMapChange && InitializationParams.World->GetGameInstance() == GetGameInstance())
	{
		bShouldLoadGameOnMapChange = false;
		if (InitializationParams.World->HasBegunPlay())
		{
			LoadCurrentGame(InitializationParams.World);
		}
		else
		{
			TWeakObjectPtr<UWorld> PendingWorld(InitializationParams.World);
			InitializationParams.World->OnWorldBeginPlay.AddWeakLambda(this, [this, PendingWorld]
			{
				if (!bIsDeinitialized && PendingWorld.IsValid()) { LoadCurrentGame(PendingWorld.Get()); }
			});
		}
		bShouldLoadGameOnMapChange = false;
	}
}

void ULimenGameSaveSubsystem::FailedToLoadDataModalDismissed(ULimenGenericModalWidget* ModalWidget, bool bAccepted)
{
	ModalWidget->OnModalResponseReceived.RemoveAll(this);

	ULimenLevelManagerSubsystem* LevelManager = GetWorld()->GetGameInstance()->GetSubsystem<ULimenLevelManagerSubsystem>();
	check(LevelManager != nullptr);

	LevelManager->OpenMainMenu();
}

void ULimenGameSaveSubsystem::FailedToSaveDataModalDismissed(ULimenGenericModalWidget* ModalWidget, bool bAccepted)
{
	ModalWidget->OnModalResponseReceived.RemoveAll(this);
}

void ULimenGameSaveSubsystem::DisplaySaveErrorModal()
{
	UGameInstance* Instance = GetGameInstance();
	if (!Instance) { return; }
	ULimenModalsSubsystem* ModalsSubsystem = Instance->GetSubsystem<ULimenModalsSubsystem>();
	if (!ModalsSubsystem) { return; }

	const ULimenGameSavesDeveloperSettings* Settings = GetDefault<ULimenGameSavesDeveloperSettings>();
	ULimenGenericModalWidget* Modal = ModalsSubsystem->DisplayConfirmationModal(Settings->SaveGameFailedModalParams);
	if (Modal) { Modal->OnModalResponseReceived.AddUObject(this, &ThisClass::FailedToSaveDataModalDismissed); }
}
