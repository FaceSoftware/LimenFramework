// Copyright FaceSoftware. All rights reserved.


#include "BlueprintAsyncActions/LimenListenForKeyInput.h"

#include "Engine/Engine.h"

ULimenListenForKeyInput* ULimenListenForKeyInput::ListenForKeyInput(UObject* WorldContext,
																	APlayerController* InPlayerController,
																	const FKey& InKey,
																	const float InTimeout,
																	const FListenForKeyInputDelegate OnKeyPressed,
																	const FListenForKeyInputDelegate OnWrongKeyPressed,
																	const FListenForKeyInputDelegate OnTimeout)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull);
	if (!World || !IsValid(InPlayerController) || InPlayerController->GetWorld() != World) return nullptr;

	auto* Instance = NewObject<ULimenListenForKeyInput>(WorldContext);
	Instance->Key = InKey;
	Instance->PlayerController = InPlayerController;
	Instance->ListeningWorld = World;
	Instance->Timeout = InTimeout;
	Instance->OnKeyPressed = OnKeyPressed;
	Instance->OnWrongKeyPressed = OnWrongKeyPressed;
	Instance->OnTimeout = OnTimeout;
	if (World->GetGameInstance()) { Instance->RegisterWithGameInstance(World); }
	return Instance;
}

void ULimenListenForKeyInput::Activate()
{
	if (bActivated || bCompleted) { return; }
	bActivated = true;
	Super::Activate();

	bUseTimeout = Timeout > 0.f;
	WorldTickHandle = FWorldDelegates::OnWorldTickStart.AddUObject(this, &ThisClass::WorldTick);
	WorldCleanupHandle = FWorldDelegates::OnWorldCleanup.AddUObject(this, &ThisClass::WorldCleanup);
}

void ULimenListenForKeyInput::WorldTick(UWorld* World, ELevelTick LevelTick, float DeltaTime)
{
	if (World != ListeningWorld.Get() || bCompleted) { return; }
	if (!PlayerController.IsValid())
	{
		Complete({});
		return;
	}

	if (bUseTimeout)
	{
		Timeout -= DeltaTime;
		if (Timeout <= 0.f)
		{
			Complete(OnTimeout);
			return;
		}
	}
	if (PlayerController->IsInputKeyDown(Key))
	{
		Complete(OnKeyPressed);
	}
	else if (PlayerController->IsInputKeyDown(EKeys::AnyKey))
	{
		Complete(OnWrongKeyPressed);
	}
}

void ULimenListenForKeyInput::Complete(const FListenForKeyInputDelegate& Callback)
{
	if (bCompleted) { return; }
	bCompleted = true;
	FWorldDelegates::OnWorldTickStart.Remove(WorldTickHandle);
	FWorldDelegates::OnWorldCleanup.Remove(WorldCleanupHandle);
	Callback.ExecuteIfBound();
	SetReadyToDestroy();
}

void ULimenListenForKeyInput::BeginDestroy()
{
	FWorldDelegates::OnWorldTickStart.Remove(WorldTickHandle);
	FWorldDelegates::OnWorldCleanup.Remove(WorldCleanupHandle);
	Super::BeginDestroy();
}

void ULimenListenForKeyInput::WorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources)
{
	if (World == ListeningWorld.Get()) { Complete({}); }
}
