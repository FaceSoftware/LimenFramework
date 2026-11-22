// Copyright Face Software. All Rights Reserved.


#include "GameMode/LimenGameModeBase.h"

#include "EngineUtils.h"
#include "Actors/LimenGameplayManager.h"
#include "Engine/LevelStreaming.h"
#include "GameState/LimenGameStateBase.h"
#include "HUD/LimenBaseHUD.h"
#include "Pawn/LimenCharacterBase.h"
#include "PlayerController/LimenPlayerControllerBase.h"
#include "PlayerState/LimenPlayerStateBase.h"


ALimenGameModeBase::ALimenGameModeBase(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer), bFullyFlushLevelStreamingAtStart(true)
{
	PrimaryActorTick.bTickEvenWhenPaused = true;
	
	bUseSeamlessTravel = true;
	DefaultPawnClass = ALimenCharacterBase::StaticClass();
	PlayerControllerClass = ALimenPlayerControllerBase::StaticClass();
	HUDClass = ALimenBaseHUD::StaticClass();
	PlayerStateClass = ALimenPlayerStateBase::StaticClass();
	GameStateClass = ALimenGameStateBase::StaticClass();
}

void ALimenGameModeBase::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	
	SetupManuallyPlacedManagers();
	SpawnManagers();
	
	if (bFullyFlushLevelStreamingAtStart)
	{
		GetWorld()->FlushLevelStreaming();
	}
}

void ALimenGameModeBase::BeginPlay()
{
	Super::BeginPlay();
}

void ALimenGameModeBase::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (GetLimenGameState())
	{
		LimenGameState->AddPlayerToPlayerList(NewPlayer->PlayerState.Get());
	}
	if (auto* PC = Cast<ALimenPlayerControllerBase>(NewPlayer))
	{
		PC->OnClientReady.AddUObject(this, &ThisClass::ClientReady);
	}
}

void ALimenGameModeBase::Logout(AController* Exiting)
{
	const APlayerController* PlayerController = Cast<APlayerController>(Exiting);
	if (PlayerController && GetLimenGameState())
	{
		LimenGameState->RemovePlayerFromPlayerList(PlayerController->PlayerState.Get());
	}
	
	Super::Logout(Exiting);
}

void ALimenGameModeBase::InitSeamlessTravelPlayer(AController* NewController)
{
	Super::InitSeamlessTravelPlayer(NewController);

	const APlayerController* PlayerController = Cast<APlayerController>(NewController);
	if (GetLimenGameState() && PlayerController)
	{
		LimenGameState->AddPlayerToPlayerList(PlayerController->PlayerState.Get());
	}
}

bool ALimenGameModeBase::SetPause(APlayerController* PC, FCanUnpause CanUnpauseDelegate)
{
	if (!Super::SetPause(PC, CanUnpauseDelegate)) return false;

	OnGamePauseStateChanged.Broadcast(true);
	return true;
}

bool ALimenGameModeBase::ClearPause()
{
	if (!Super::ClearPause()) return false;

	OnGamePauseStateChanged.Broadcast(false);
	return true;
}

void ALimenGameModeBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	
	if (GameState)
	{
		TickGameState(GameState, DeltaSeconds);
	}
}

ALimenGameStateBase* ALimenGameModeBase::GetLimenGameState()
{
	LimenGameState = GetGameState<ALimenGameStateBase>();
	check(LimenGameState.IsValid())
	
	return LimenGameState.Get();
}

void ALimenGameModeBase::ResetManagers()
{
	for (auto& [Class, Manager] : ManagersList)
	{
		Manager->Reset();
	}
}

void ALimenGameModeBase::RegisterActorWithManager(AActor* Actor, const FGameplayTag& Id)
{
	for (ALimenGameplayManager* ManagerPtr : GetManagers<ALimenGameplayManager>())
	{
		ManagerPtr->NotifyActorRegistry(Id, Actor);
	}
}

const TSet<TWeakObjectPtr<ALimenPlayerControllerBase>>& ALimenGameModeBase::GetReadyPlayers() const
{
	return ReadyPlayers;
}

void ALimenGameModeBase::InitialLevelStreamingComplete()
{
}

void ALimenGameModeBase::ClientReady(ALimenPlayerControllerBase* PlayerController)
{
	ReadyPlayers.Add(PlayerController);
}

void ALimenGameModeBase::TickGameState(AGameStateBase* InGameState, float DeltaSeconds)
{
	for (auto& Player : InGameState->PlayerArray)
	{
		TickPlayerState(Player.Get(), DeltaSeconds);
	}
}

void ALimenGameModeBase::TickPlayerState(APlayerState* InPlayerState, float DeltaSeconds)
{
}

void ALimenGameModeBase::SetupManuallyPlacedManagers()
{
	for (TActorIterator<ALimenGameplayManager> It(GetWorld()); It; ++It)
	{
		It->BindGameMode(this);
		ManagersList.Add(It->GetClass(), TWeakObjectPtr(*It));
	}
}

void ALimenGameModeBase::SpawnManagers()
{
	for (auto& ManagerSoftClassPtr : ManagersClassList)
	{
		if (!ensureAlwaysMsgf(!ManagerSoftClassPtr.IsNull(), TEXT("Null manager class")))
		{
			continue;
		}

		TSubclassOf<ALimenGameplayManager> ManagerClass = ManagerSoftClassPtr.LoadSynchronous();
		if (!ensureAlwaysMsgf(ManagerClass, TEXT("Invalid manager class")))
		{
			continue;
		}

		auto* ManagerInstance = GetWorld()->SpawnActor<ALimenGameplayManager>(ManagerClass);
		if (!ensureAlwaysMsgf(IsValid(ManagerInstance), TEXT("Failed to spawn Manager of class %s"), *ManagerClass->GetName()))
		{
			continue;
		}
		
		ManagerInstance->BindGameMode(this);
		ManagersList.Add(ManagerClass, TWeakObjectPtr(ManagerInstance));
	}
}
