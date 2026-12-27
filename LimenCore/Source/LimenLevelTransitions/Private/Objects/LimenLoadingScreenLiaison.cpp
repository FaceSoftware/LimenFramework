// Copyright FaceSoftware. All rights reserved.


/**
 * @file
 * Loading screen backend implementations: a ticked UMG widget backend (Lyra-like)
 * and a MoviePlayer-based backend, both driven by ULimenLevelTransitionSubsystem.
 */

#include "Objects/LimenLoadingScreenLiaison.h"

#include "ShaderPipelineCache.h"
#include "Framework/Application/IInputProcessor.h"
#include "Objects/LimenLoadingScreenParameters.h"
#include "UMG/LimenLoadingScreenWidget.h"
#include "MoviePlayer.h"
#include "Components/ActorComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "Interface/LimenAsyncInitializer.h"


namespace
{
	// Scans all actors (and their registered components) for async initializers that are still working.
	bool HasPendingInitializers(UWorld* World)
	{
		if (!World) { return false; }
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* Actor = *It;
			if (!IsValid(Actor) || Actor->IsActorBeingDestroyed()) { continue; }
			if (Actor->Implements<ULimenAsyncInitializer>() && ILimenAsyncInitializer::Execute_IsWorking(Actor)) { return true; }
			TInlineComponentArray<UActorComponent*> Components(Actor);
			for (UActorComponent* Component : Components)
			{
				if (IsValid(Component) && Component->IsRegistered() && Component->Implements<ULimenAsyncInitializer>() &&
					ILimenAsyncInitializer::Execute_IsWorking(Component)) { return true; }
			}
		}
		return false;
	}

	// Swallows input while the loading screen is up. Releases pass through so inputs held beforehand can be let go.
	class FLimenLoadingScreenInputPreProcessor final : public IInputProcessor
	{
	public:
		// InSkipProcessor is optional; it sees presses before they are swallowed.
		explicit FLimenLoadingScreenInputPreProcessor(TSharedPtr<FLimenSkipInputProcessor> InSkipProcessor)
			: SkipProcessor(MoveTemp(InSkipProcessor))
		{
		}

		virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}
		virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
		{
			if (SkipProcessor.IsValid()) { SkipProcessor->HandleKeyDownEvent(SlateApp, InKeyEvent); }
			return true;
		}
		virtual bool HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override { return false; }
		virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent) override { return true; }
		virtual bool HandleMouseMoveEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override { return true; }
		virtual bool HandleMouseButtonDownEvent( FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
		{
			if (SkipProcessor.IsValid()) { SkipProcessor->HandleMouseButtonDownEvent(SlateApp, MouseEvent); }
			return true;
		}
		virtual bool HandleMouseButtonUpEvent( FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override { return false; }
		virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override { return true; }
		virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication& SlateApp, const FPointerEvent& InWheelEvent, const FPointerEvent* InGestureEvent) override { return true; }
		virtual bool HandleMotionDetectedEvent(FSlateApplication& SlateApp, const FMotionEvent& MotionEvent) override { return true; }
		virtual const TCHAR* GetDebugName() const override { return TEXT("FLimenLoadingScreenInputPreProcessor"); }

	private:
		TSharedPtr<FLimenSkipInputProcessor> SkipProcessor;
	};

	// Exact package match, so an entry for a map does not also match maps that share its name as a prefix.
	bool IsSameMap(const FString& MapName, const TSoftObjectPtr<UWorld>& Key)
	{
		return UWorld::RemovePIEPrefix(MapName).Equals(Key.GetLongPackageName(), ESearchCase::IgnoreCase);
	}
}

UWorld* ULimenLoadingScreenLiaison::GetWorld() const
{
	return GetOuter() ? GetOuter()->GetWorld() : nullptr;
}

ULimenLyraLikeLoadingScreenLiaison::ULimenLyraLikeLoadingScreenLiaison() : FTickableGameObject(ETickableTickType::Never)
{
}

void ULimenLyraLikeLoadingScreenLiaison::Initialize(
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData,
	TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen)
{
	// Super::Initialize(InLoadingScreenData, InDefaultLoadingScreen);
	
	LoadingScreenData = InLoadingScreenData; check(LoadingScreenData)
	DefaultLoadingScreen = InDefaultLoadingScreen; check(DefaultLoadingScreen)
	
	FCoreUObjectDelegates::PreLoadMapWithContext.RemoveAll(this);
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
	FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &ThisClass::HandlePreLoadMap);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ThisClass::HandlePostLoadMap);
	
	SetTickableTickType(ETickableTickType::Conditional);
}

void ULimenLyraLikeLoadingScreenLiaison::Deinitialize()
{
	SetTickableTickType(ETickableTickType::Never);
	ChangePerformanceSettings(false);
	if (LoadingScreenWidget.IsValid()) { LoadingScreenWidget->HideWidget(true, true); }
	LoadingScreenWidget.Reset();
	CurrentLoadingScreenSettings.Reset();
	LoadingScreenData = nullptr;
	DefaultLoadingScreen = nullptr;
	Cache = {};
	UnblockInput();
	
	FCoreUObjectDelegates::PreLoadMapWithContext.RemoveAll(this);
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
}

bool ULimenLyraLikeLoadingScreenLiaison::IsLoadingScreenActive() const
{
	// return Super::IsLoadingScreenActive();
	return LoadingScreenWidget.IsValid() && LoadingScreenWidget->IsVisible();
}

int32 ULimenLyraLikeLoadingScreenLiaison::GetRemainingPSOs() const
{
	// return Super::GetPSOsLeft();
	return Cache.PSOsLeft;
}

int32 ULimenLyraLikeLoadingScreenLiaison::GetTotalPSOs() const
{
	// return Super::GetTotalPSOs();
	return Cache.TotalPSOs;
}

ULimenLoadingScreenLiaison::FPSOProgress& ULimenLyraLikeLoadingScreenLiaison::GetPSOProgressDelegate()
{
	// return Super::GetPSOProgressDelegate();
	return OnPSOProgressUpdated;
}

ULimenLoadingScreenLiaison::FLoadingCompleted& ULimenLyraLikeLoadingScreenLiaison::GetLoadingCompletedDelegate()
{
	// return Super::GetLoadingCompletedDelegate();
	return OnLoadingCompleted;
}

const ULimenLoadingScreenParameters* ULimenLyraLikeLoadingScreenLiaison::GetCurrentLoadingScreenParameters() const
{
	// return Super::GetCurrentLoadingScreenParameters();
	return CurrentLoadingScreenSettings.Get();
}

bool ULimenLyraLikeLoadingScreenLiaison::IsTickableWhenPaused() const
{
	// return FTickableGameObject::IsTickableWhenPaused();
	return true;
}

bool ULimenLyraLikeLoadingScreenLiaison::IsTickableInEditor() const
{
	// return FTickableGameObject::IsTickableInEditor();
	return false;
}

UWorld* ULimenLyraLikeLoadingScreenLiaison::GetTickableGameObjectWorld() const
{
	// return FTickableGameObject::GetTickableGameObjectWorld();
	return GetWorld();
}

void ULimenLyraLikeLoadingScreenLiaison::Tick(float DeltaTime)
{
	TickLoadingScreen(DeltaTime);
}

ETickableTickType ULimenLyraLikeLoadingScreenLiaison::GetTickableTickType() const
{
	// return FTickableGameObject::GetTickableTickType();
	return ETickableTickType::Conditional;
}

bool ULimenLyraLikeLoadingScreenLiaison::IsTickable() const
{
	// return FTickableGameObject::IsTickable();
	return IsLoadingScreenActive();
}

TStatId ULimenLyraLikeLoadingScreenLiaison::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(ULimenLyraLikeLoadingScreenBackend, STATGROUP_Tickables);
}

void ULimenLyraLikeLoadingScreenLiaison::TickLoadingScreen(float DeltaTime)
{
	if (!CurrentLoadingScreenSettings.IsValid() || Cache.bIsLoadingScreenNotifiedToHide)
	{
		return;
	}

	if (IsLoadingScreenActive())
	{
		Cache.SecondsShown += DeltaTime;

#if !WITH_EDITOR
		if (const uint32 NewPSOsLeft = FShaderPipelineCache::NumPrecompilesRemaining(); NewPSOsLeft != Cache.PSOsLeft)
		{
			Cache.PSOsLeft = NewPSOsLeft;
			if (Cache.PSOsLeft > Cache.TotalPSOs)
			{
				Cache.TotalPSOs = Cache.PSOsLeft;
			}
			OnPSOProgressUpdated.Broadcast(Cache.TotalPSOs, Cache.PSOsLeft);
		}
		if (FShaderPipelineCache::IsBatchingPaused() && Cache.PSOsLeft > 0)
		{
			// Somehow it pauses sometimes, even though resume was called...
			FShaderPipelineCache::ResumeBatching();
		}
#endif
	}
	
	const bool bShouldShow = ShouldShowLoadingScreen();
	if (bShouldShow && !IsLoadingScreenActive())
	{
		Cache.SecondsShown = 0;
		DisplayLoadingScreen();
		Cache.bIsLoadingScreenNotifiedToHide = false;
	}
	
	if (Cache.bWorkComplete)
	{
		NotifyLoadingCompleted();
		// A listener may have torn down or restarted the transition.
		if (!Cache.bCompletionNotified || !CurrentLoadingScreenSettings.IsValid()) { return; }
	}
	
	if (!bShouldShow && IsLoadingScreenActive() && !Cache.bIsLoadingScreenNotifiedToHide)
	{
		Cache.bIsLoadingScreenNotifiedToHide = true;
		Cache.TotalPSOs = 0;
#if !WITH_EDITOR
		if (!FShaderPipelineCache::IsBatchingPaused() && FShaderPipelineCache::NumPrecompilesRemaining() > 0)
		{
			FShaderPipelineCache::PauseBatching();
		}
#endif
		HideLoadingScreen();
	}
}

void ULimenLyraLikeLoadingScreenLiaison::HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName)
{
	if (!LoadingScreenData || !DefaultLoadingScreen) { return; }
	ChangePerformanceSettings(false);
	UnblockInput();
	if (LoadingScreenWidget.IsValid()) { LoadingScreenWidget->HideWidget(true, true); }
	LoadingScreenWidget.Reset();
	CurrentLoadingScreenSettings.Reset();
	Cache = {};
	for (const TTuple<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>& MapLoadingScreen : *LoadingScreenData)
	{
		if (IsSameMap(MapName, MapLoadingScreen.Key))
		{
			CurrentLoadingScreenSettings = TStrongObjectPtr(MapLoadingScreen.Value.LoadSynchronous());
			break;
		}
	}
	
	if (!CurrentLoadingScreenSettings.IsValid())
	{
		CurrentLoadingScreenSettings = TStrongObjectPtr(DefaultLoadingScreen->LoadSynchronous());
	}
	if (!CurrentLoadingScreenSettings.IsValid())
	{
		return;
	}
	
	Cache.bIsPreLoadingLevel = true;
	if (GEngine->IsInitialized())
	{
		TickLoadingScreen(0);
	}
}

void ULimenLyraLikeLoadingScreenLiaison::HandlePostLoadMap(UWorld* World)
{
	Cache.bIsPreLoadingLevel = false;
	// The new world's WorldSettings does not carry the streaming priority flag.
	if (IsLoadingScreenActive()) { ChangePerformanceSettings(true); }
	if (GEngine) { GEngine->ForceGarbageCollection(true); }
}

void ULimenLyraLikeLoadingScreenLiaison::DisplayLoadingScreen()
{
	if (!CurrentLoadingScreenSettings.IsValid() || !GetWorld() || !GetWorld()->GetGameInstance() ||
		!GetWorld()->GetGameViewport() || !FSlateApplication::IsInitialized()) { return; }
	
	const TSubclassOf<ULimenLoadingScreenWidget> WidgetClass = CurrentLoadingScreenSettings->GetLoadingScreenWidgetClass();
	if (!WidgetClass) { return; }
	
	check(!LoadingScreenWidget.IsValid())
	
	UUserWidget* Instance = UUserWidget::CreateWidgetInstance(*GetWorld()->GetGameInstance(), WidgetClass, NAME_None);
	LoadingScreenWidget = Cast<ULimenLoadingScreenWidget>(Instance);
	if (!LoadingScreenWidget.IsValid()) { return; }
	LoadingScreenWidget->ShowWidget();
	BlockInput();
	ChangePerformanceSettings(true);
	
	FSlateApplication::Get().Tick();
	
#if !WITH_EDITOR
	if (!FShaderPipelineCache::IsBatchingPaused())
	{
		FShaderPipelineCache::PauseBatching();
	}
	FShaderPipelineCache::SetBatchMode(FShaderPipelineCache::BatchMode::Background);
	
	Cache.TotalPSOs = FShaderPipelineCache::NumPrecompilesRemaining();
	Cache.PSOsLeft = Cache.TotalPSOs;
#endif
}

void ULimenLyraLikeLoadingScreenLiaison::HideLoadingScreen()
{	
	Cache.bIsLoadingScreenNotifiedToHide = true;
	ChangePerformanceSettings(false);
	UnblockInput();
	if (LoadingScreenWidget.IsValid())
	{
		LoadingScreenWidget->HideWidget(false);
		LoadingScreenWidget.Reset();
	}
	NotifyLoadingCompleted();
}

void ULimenLyraLikeLoadingScreenLiaison::NotifyLoadingCompleted()
{
	if (Cache.bCompletionNotified) { return; }
	Cache.bCompletionNotified = true;
	OnLoadingCompleted.Broadcast();
}

bool ULimenLyraLikeLoadingScreenLiaison::ShouldShowLoadingScreen() const
{
	if (!CurrentLoadingScreenSettings.IsValid() || !GetWorld()) { return false; }
	
	bool bWorkPending = Cache.bIsPreLoadingLevel;
#if !WITH_EDITOR
	bWorkPending = bWorkPending || FShaderPipelineCache::NumPrecompilesRemaining() > 0;
#endif
	bWorkPending = bWorkPending || HasPendingInitializers(GetWorld());
	for (const ULevelStreaming* StreamingLevel : GetWorld()->GetStreamingLevels())
	{
		bWorkPending = bWorkPending || (StreamingLevel && StreamingLevel->IsStreamingStatePending());
	}
	
	Cache.bWorkComplete = !bWorkPending;
	if (bWorkPending)
	{
		Cache.bSkipRequested = false;
		return true;
	}
	
	if (CurrentLoadingScreenSettings->CanEverBeDismissed() && Cache.bSkipRequested) { return false; }
	if (CurrentLoadingScreenSettings->GetLoadingScreenBehaviour() == ELimenLoadingScreenBehaviour::Persistent) { return true; }
	if (Cache.SecondsShown < CurrentLoadingScreenSettings->GetMinimumDisplayTimeSeconds())
	{
		return true;
	}

	Cache.PostCompletedSecondsShown += GetWorld()->GetDeltaSeconds();
	if (Cache.PostCompletedSecondsShown < CurrentLoadingScreenSettings->GetPostCompleteDisplayTime())
	{
		return true;
	}

	Cache.PostCompletedSecondsShown = 0.f;
	return false;
}

void ULimenLyraLikeLoadingScreenLiaison::BlockInput()
{
	// A valid processor is already registered.
	if (InputPreProcessor.IsValid() || !FSlateApplication::IsInitialized()) { return; }
	
	TSharedPtr<FLimenSkipInputProcessor> SkipProcessor;
	if (CurrentLoadingScreenSettings.IsValid() && CurrentLoadingScreenSettings->CanEverBeDismissed())
	{
		TWeakObjectPtr WeakThis(this);
		SkipProcessor = MakeShared<FLimenSkipInputProcessor>(CurrentLoadingScreenSettings->GetKeysToDismiss(), [WeakThis]
		{
			if (WeakThis.IsValid())
			{
				WeakThis->HandleSkipRequested();
			}
		});
	}
	
	InputPreProcessor = MakeShared<FLimenLoadingScreenInputPreProcessor>(MoveTemp(SkipProcessor));
	FSlateApplication::Get().RegisterInputPreProcessor(InputPreProcessor, 0);
}

void ULimenLyraLikeLoadingScreenLiaison::UnblockInput()
{
	if (!InputPreProcessor.IsValid()) { return; }
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(InputPreProcessor);
	}
	InputPreProcessor.Reset();
	
	// A stick released while its events were swallowed would otherwise stay latched.
	if (const UWorld* World = GetWorld())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PlayerController = It->Get();
			if (PlayerController && PlayerController->IsLocalController()) { PlayerController->FlushPressedKeys(); }
		}
	}
}

void ULimenLyraLikeLoadingScreenLiaison::HandleSkipRequested()
{
	// Requests made while work is pending are ignored.
	if (Cache.bWorkComplete) { Cache.bSkipRequested = true; }
}

void ULimenLyraLikeLoadingScreenLiaison::ChangePerformanceSettings(bool bEnablingLoadingScreen) const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UGameViewportClient* GameViewportClient = GameInstance ? GameInstance->GetGameViewportClient() : nullptr;
	if (!GameViewportClient) { return; }
	GameViewportClient->bDisableWorldRendering = bEnablingLoadingScreen;

	// Make sure to prioritize streaming in levels if the loading screen is up
	if (const UWorld* ViewportWorld = GameViewportClient->GetWorld())
	{
		if (AWorldSettings* WorldSettings = ViewportWorld->GetWorldSettings(false, false))
		{
			WorldSettings->bHighPriorityLoadingLocal = bEnablingLoadingScreen;
		}
	}
}

FLimenSkipInputProcessor::FLimenSkipInputProcessor(TSet<FKey> InKeysToDismiss, TFunction<void()> InOnSkipRequested)
	: KeysToDismiss(MoveTemp(InKeysToDismiss)), OnSkipRequested(MoveTemp(InOnSkipRequested))
{
}


void FLimenSkipInputProcessor::Tick(const float DeltaTime, FSlateApplication& SlateApp,
	TSharedRef<ICursor> Cursor)
{
}

bool FLimenSkipInputProcessor::HandleKeyDownEvent(FSlateApplication& SlateApp,
	const FKeyEvent& InKeyEvent)
{	
	if (!InKeyEvent.IsRepeat())
	{
		const FKey Key = InKeyEvent.GetKey(); 
		return ProcessKey(Key);
	}
	
	return IInputProcessor::HandleKeyDownEvent(SlateApp, InKeyEvent);
}

bool FLimenSkipInputProcessor::HandleMouseButtonDownEvent(FSlateApplication& SlateApp,
	const FPointerEvent& MouseEvent)
{
	if (!MouseEvent.IsRepeat())
	{
		const FKey Key = MouseEvent.GetEffectingButton(); 
		return ProcessKey(Key);
	}
	
	return IInputProcessor::HandleMouseButtonDownEvent(SlateApp, MouseEvent);
}

bool FLimenSkipInputProcessor::ProcessKey(const FKey& InKey)
{
	if ((KeysToDismiss.IsEmpty() || KeysToDismiss.Contains(InKey)) && OnSkipRequested)
	{
		OnSkipRequested();
		return true;
	}
	
	return false;
}

ULimenMoviePlayerLoadingScreenLiaison::ULimenMoviePlayerLoadingScreenLiaison()
{
}

void ULimenMoviePlayerLoadingScreenLiaison::Initialize(
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData,
	TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen)
{
	Deinitialize();
	
	if (IsMoviePlayerEnabled())
	{
		LoadingScreenData = InLoadingScreenData;
		DefaultLoadingScreen = InDefaultLoadingScreen;
		
		Cache.MoviePlaybackStartedHandle = GetMoviePlayer()->OnMoviePlaybackStarted()
			.AddUObject(this, &ThisClass::HandleMoviePlaybackStarted);
		
		Cache.MoviePlaybackFinishedHandle = GetMoviePlayer()->OnMoviePlaybackFinished()
			.AddUObject(this, &ThisClass::HandleMoviePlaybackFinished);
		
		FCoreUObjectDelegates::PreLoadMapWithContext.Remove(Cache.PreLoadMapWithContextHandle);
		Cache.PreLoadMapWithContextHandle = FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &ThisClass::HandlePreLoadMap);
		
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().OnPreTick().Remove(Cache.SlatePreTickHandle);
			Cache.SlatePreTickHandle = FSlateApplication::Get().OnPreTick().AddUObject(this, &ThisClass::SlatePreTick);
		}
	}
}

void ULimenMoviePlayerLoadingScreenLiaison::Deinitialize()
{
	// Super::Deinitialize();
	Cache.bIsActive = false;
	Cache.bLoadingScreenHiding = false;
	++Cache.TransitionId;
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().OnPreTick().Remove(Cache.SlatePreTickHandle);
		if (Cache.SkipInputProcessor.IsValid())
		{
			FSlateApplication::Get().UnregisterInputPreProcessor(Cache.SkipInputProcessor);
		}
	}
	Cache.SkipInputProcessor.Reset();
	FCoreUObjectDelegates::PreLoadMapWithContext.Remove(Cache.PreLoadMapWithContextHandle);
	if (IsMoviePlayerEnabled())
	{
		GetMoviePlayer()->OnMoviePlaybackStarted().Remove(Cache.MoviePlaybackStartedHandle);
		GetMoviePlayer()->OnMoviePlaybackFinished().Remove(Cache.MoviePlaybackFinishedHandle);
	}
	LoadingScreenWidget.Reset();
	CurrentLoadingScreenSettings.Reset();
	LoadingScreenData = nullptr;
	DefaultLoadingScreen = nullptr;
}

bool ULimenMoviePlayerLoadingScreenLiaison::IsLoadingScreenActive() const
{
	return Cache.bIsActive;
}

int32 ULimenMoviePlayerLoadingScreenLiaison::GetRemainingPSOs() const
{
	return static_cast<int32>(IsMoviePlayerEnabled() ? Cache.RemainingPSOs : 0u);
}

int32 ULimenMoviePlayerLoadingScreenLiaison::GetTotalPSOs() const
{
	return static_cast<int32>(IsMoviePlayerEnabled() ? Cache.TotalPSOs : 0u);
}

ULimenLoadingScreenLiaison::FPSOProgress& ULimenMoviePlayerLoadingScreenLiaison::GetPSOProgressDelegate()
{
	// return Super::GetPSOProgressDelegate();
	return OnPSOProgressUpdated;
}

ULimenLoadingScreenLiaison::FLoadingCompleted& ULimenMoviePlayerLoadingScreenLiaison::GetLoadingCompletedDelegate()
{
	// return Super::GetLoadingCompletedDelegate();
	return OnLoadingCompleted;
}

const ULimenLoadingScreenParameters* ULimenMoviePlayerLoadingScreenLiaison::GetCurrentLoadingScreenParameters() const
{
	// return Super::GetCurrentLoadingScreenParameters();
	return CurrentLoadingScreenSettings.Get();
}

void ULimenMoviePlayerLoadingScreenLiaison::HandleMoviePlaybackStarted()
{
	Cache.bIsActive = true;
	Cache.bSignaledPSOsDone = false;
	Cache.bLoadingScreenHiding = false;
	Cache.StartTime = FPlatformTime::Seconds();
	++Cache.TransitionId;
	
	if (CurrentLoadingScreenSettings.IsValid() && CurrentLoadingScreenSettings->CanEverBeDismissed())
	{
		const TSet<FKey>& KeysToSkip = CurrentLoadingScreenSettings->GetKeysToDismiss();
		
		TWeakObjectPtr WeakThis(this);
		Cache.SkipInputProcessor = MakeShared<FLimenSkipInputProcessor>(KeysToSkip, [WeakThis]
		{
			if (WeakThis.IsValid())
			{
				WeakThis->HandleSkipRequested();
			}
		});
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().RegisterInputPreProcessor(Cache.SkipInputProcessor, 0);
		}
	}
}

void ULimenMoviePlayerLoadingScreenLiaison::HandleMoviePlaybackFinished()
{
	if (FSlateApplication::IsInitialized() && Cache.SkipInputProcessor.IsValid())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(Cache.SkipInputProcessor);
	}
	
	Cache.bIsActive = false;
	Cache.bSignaledPSOsDone = false;
	Cache.bLoadingScreenHiding = false;
	Cache.SkipInputProcessor.Reset();

#if !WITH_EDITOR
	if (!FShaderPipelineCache::IsBatchingPaused())
	{
		FShaderPipelineCache::PauseBatching();
	}
#endif
	
	LoadingScreenWidget.Reset();
	CurrentLoadingScreenSettings.Reset();
}

void ULimenMoviePlayerLoadingScreenLiaison::HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName)
{
	if (!LoadingScreenData || !DefaultLoadingScreen) { return; }
	++Cache.TransitionId;
	Cache.bIsActive = false;
	CurrentLoadingScreenSettings.Reset();
	LoadingScreenWidget.Reset();

	for (const auto& MapLoadingScreen : *LoadingScreenData)
	{
		if (IsSameMap(MapName, MapLoadingScreen.Key))
		{
			CurrentLoadingScreenSettings = TStrongObjectPtr(MapLoadingScreen.Value.LoadSynchronous());
			break;
		}
	}

	if (!CurrentLoadingScreenSettings.IsValid())
	{
		CurrentLoadingScreenSettings = TStrongObjectPtr(DefaultLoadingScreen->LoadSynchronous());
	}
	if (!CurrentLoadingScreenSettings.IsValid())
	{
		return;
	}
	
	if (const TSubclassOf<ULimenLoadingScreenWidget> WidgetClass = CurrentLoadingScreenSettings->GetLoadingScreenWidgetClass())
	{
		if (WorldContext.OwningGameInstance)
		{
			UUserWidget* Instance = UUserWidget::CreateWidgetInstance(*WorldContext.OwningGameInstance, WidgetClass, NAME_None);
			LoadingScreenWidget = TStrongObjectPtr(Cast<ULimenLoadingScreenWidget>(Instance));
		}
	}
	
#if !WITH_EDITOR
	if (!FShaderPipelineCache::IsBatchingPaused())
	{
		FShaderPipelineCache::PauseBatching();
	}
	
	Cache.TotalPSOs = FShaderPipelineCache::NumPrecompilesRemaining();
	Cache.RemainingPSOs = Cache.TotalPSOs;
	FShaderPipelineCache::SetBatchMode(FShaderPipelineCache::BatchMode::Fast);
#endif

	FLoadingScreenAttributes Attributes;
	Attributes.WidgetLoadingScreen = LoadingScreenWidget.IsValid() ? LoadingScreenWidget->TakeWidget() : TSharedPtr<SWidget>();
	Attributes.MinimumLoadingScreenDisplayTime = 0.f;
	Attributes.bAutoCompleteWhenLoadingCompletes = false;
	Attributes.bWaitForManualStop = true;
	Attributes.bAllowEngineTick = false;
	Attributes.bMoviesAreSkippable = false;
	Attributes.PlaybackType = EMoviePlaybackType::MT_Normal;

	GetMoviePlayer()->SetupLoadingScreen(Attributes);
}

void ULimenMoviePlayerLoadingScreenLiaison::SlatePreTick(float DeltaTime)
{
	TickLoadingScreen(DeltaTime);
}

void ULimenMoviePlayerLoadingScreenLiaison::TickLoadingScreen(float DeltaTime)
{
	if (!Cache.bIsActive || Cache.bLoadingScreenHiding || !IsInGameThread())
	{
		return;
	}

	IGameMoviePlayer* MoviePlayer = GetMoviePlayer();
	// IsMovieCurrentlyPlaying() is (SyncMechanism != NULL).
	// It stays true during LoadMap and flips to false right before WaitForMovieToFinish()'s while loop.
	if (!MoviePlayer || MoviePlayer->IsMovieCurrentlyPlaying())
	{
		return;
	}

	// Phase 1: Drain bundled PSOs (only runs until Remaining == 0)
	if (!Cache.bSignaledPSOsDone)
	{
#if !WITH_EDITOR
		if (FShaderPipelineCache::IsBatchingPaused())
		{
			FShaderPipelineCache::ResumeBatching();
		}

		// bAllowEngineTick == false skips GEngine->Tick(), so drive FTickableObjectRenderThread manually
		ENQUEUE_RENDER_COMMAND(TickPSOCacheDuringMoviePlayer)(
			[](FRHICommandListImmediate& RHICmdList)
			{
				TickRenderingTickables(RHICmdList);
			});

		const uint32 PreviousRemaining = Cache.RemainingPSOs;
		const uint32 CurrentRemaining = FShaderPipelineCache::NumPrecompilesRemaining();
		if (PreviousRemaining != CurrentRemaining)
		{
			Cache.RemainingPSOs = CurrentRemaining;
			if (CurrentRemaining > Cache.TotalPSOs)
			{
				Cache.TotalPSOs = CurrentRemaining;
			}
			OnPSOProgressUpdated.Broadcast(Cache.TotalPSOs, CurrentRemaining);
		}

		if (CurrentRemaining > 0)
		{
			return;
		}
#endif

		if (HasPendingInitializers(GetWorld())) { return; }
		Cache.bSignaledPSOsDone = true;
		const uint32 CompletedTransitionId = Cache.TransitionId;
		OnLoadingCompleted.Broadcast();
		if (!Cache.bIsActive || Cache.TransitionId != CompletedTransitionId) { return; }
	}

	// Phase 2: Wait for MinimumDisplayTime (Timed / Dismissable) or hold indefinitely (Persistent)
	if (!CurrentLoadingScreenSettings.IsValid())
	{
		BeginHideAndComplete();
		return;
	}

	if (CurrentLoadingScreenSettings->GetLoadingScreenBehaviour() == ELimenLoadingScreenBehaviour::Persistent)
	{
		return;
	}

	const float MinDisplayTime = FMath::Max(0.0f, CurrentLoadingScreenSettings->GetMinimumDisplayTimeSeconds());
	const float HideAnimDuration = LoadingScreenWidget.IsValid()
		? FMath::Max(0.0f, LoadingScreenWidget->GetHideAnimationDuration())
		: 0.0f;

	// Start hiding early enough that the hide animation finishes right as MinDisplayTime elapses
	const double TargetHideStartTime = FMath::Max(0.0, static_cast<double>(MinDisplayTime - HideAnimDuration));
	const double Elapsed = FPlatformTime::Seconds() - Cache.StartTime;
	if (Elapsed >= TargetHideStartTime)
	{
		BeginHideAndComplete();
	}
}

void ULimenMoviePlayerLoadingScreenLiaison::HandleSkipRequested()
{
	if (!Cache.bIsActive || !Cache.bSignaledPSOsDone || Cache.bLoadingScreenHiding || !IsInGameThread())
	{
		return;
	}

	BeginHideAndComplete();
}

void ULimenMoviePlayerLoadingScreenLiaison::BeginHideAndComplete()
{
	if (Cache.bLoadingScreenHiding) { return; }
	
	Cache.bLoadingScreenHiding = true;

	auto CompleteMoviePlayer = []
	{
		if (IsMoviePlayerEnabled())
		{
			IGameMoviePlayer* MoviePlayer = GetMoviePlayer();
			MoviePlayer->StopMovie();
			MoviePlayer->ForceCompletion();
		}
	};

	if (LoadingScreenWidget.IsValid())
	{
		const uint32 ActiveTransitionId = Cache.TransitionId;
		TWeakObjectPtr WeakThis(this);

		LoadingScreenWidget->HideWidget(FLimenWidgetHidden::CreateLambda(
			[WeakThis, ActiveTransitionId, CompleteMoviePlayer]
			{
				if (!WeakThis.IsValid() || !WeakThis->Cache.bIsActive || WeakThis->Cache.TransitionId != ActiveTransitionId)
				{
					return;
				}

				++WeakThis->Cache.TransitionId;
				CompleteMoviePlayer();
			}
		), true);
	}
	else
	{
		CompleteMoviePlayer();
	}
}
