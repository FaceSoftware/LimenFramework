// Copyright FaceSoftware. All rights reserved.


#include "Objects/LimenLoadingScreenBackend.h"

#include "ShaderPipelineCache.h"
#include "Framework/Application/IInputProcessor.h"
#include "Objects/LimenLoadingScreenParameters.h"
#include "UMG/LimenLoadingScreenWidget.h"
#include "MoviePlayer.h"


namespace
{
	class FLimenLoadingScreenInputPreProcessor final : public IInputProcessor
	{
	public:
		virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}
		virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override { return false; }
		virtual bool HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override { return false; }
		virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent) override { return false; }
		virtual bool HandleMouseMoveEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override { return false; }
		virtual bool HandleMouseButtonDownEvent( FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override { return false; }
		virtual bool HandleMouseButtonUpEvent( FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override { return false; }
		virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override { return false; }
		virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication& SlateApp, const FPointerEvent& InWheelEvent, const FPointerEvent* InGestureEvent) override { return false; }
		virtual bool HandleMotionDetectedEvent(FSlateApplication& SlateApp, const FMotionEvent& MotionEvent) override { return false; }
		virtual const TCHAR* GetDebugName() const override { return TEXT("FLimenLoadingScreenInputPreProcessor"); }
	};
}

ULimenLyraLikeLoadingScreenBackend::ULimenLyraLikeLoadingScreenBackend() : FTickableGameObject(ETickableTickType::Never)
{
}

void ULimenLyraLikeLoadingScreenBackend::Initialize(
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData,
	TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen)
{
	// Super::Initialize(InLoadingScreenData, InDefaultLoadingScreen);
	
	LoadingScreenData = InLoadingScreenData; check(LoadingScreenData)
	DefaultLoadingScreen = InDefaultLoadingScreen; check(DefaultLoadingScreen)
	
	FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &ThisClass::HandlePreLoadMap);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ThisClass::HandlePostLoadMap);
	
	SetTickableTickType(ETickableTickType::Conditional);
}

void ULimenLyraLikeLoadingScreenBackend::Deinitialize()
{
	Super::Deinitialize();
	
	LoadingScreenWidget = nullptr;
	
	FCoreUObjectDelegates::PreLoadMapWithContext.RemoveAll(this);
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
}

bool ULimenLyraLikeLoadingScreenBackend::IsLoadingScreenActive() const
{
	// return Super::IsLoadingScreenActive();
	return LoadingScreenWidget.IsValid() && LoadingScreenWidget->IsVisible();
}

int32 ULimenLyraLikeLoadingScreenBackend::GetRemainingPSOs() const
{
	// return Super::GetPSOsLeft();
	return Cache.PSOsLeft;
}

int32 ULimenLyraLikeLoadingScreenBackend::GetTotalPSOs() const
{
	// return Super::GetTotalPSOs();
	return Cache.TotalPSOs;
}

ULimenLoadingScreenBackend::FPSOProgress& ULimenLyraLikeLoadingScreenBackend::GetPSOProgressDelegate()
{
	// return Super::GetPSOProgressDelegate();
	return OnPSOProgressUpdated;
}

bool ULimenLyraLikeLoadingScreenBackend::IsTickableWhenPaused() const
{
	// return FTickableGameObject::IsTickableWhenPaused();
	return true;
}

bool ULimenLyraLikeLoadingScreenBackend::IsTickableInEditor() const
{
	// return FTickableGameObject::IsTickableInEditor();
	return false;
}

UWorld* ULimenLyraLikeLoadingScreenBackend::GetTickableGameObjectWorld() const
{
	// return FTickableGameObject::GetTickableGameObjectWorld();
	return GetWorld();
}

void ULimenLyraLikeLoadingScreenBackend::Tick(float DeltaTime)
{
	TickLoadingScreen(DeltaTime);
}

ETickableTickType ULimenLyraLikeLoadingScreenBackend::GetTickableTickType() const
{
	// return FTickableGameObject::GetTickableTickType();
	return ETickableTickType::Conditional;
}

bool ULimenLyraLikeLoadingScreenBackend::IsTickable() const
{
	// return FTickableGameObject::IsTickable();
	return IsLoadingScreenActive();
}

TStatId ULimenLyraLikeLoadingScreenBackend::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(ULimenLyraLikeLoadingScreenBackend, STATGROUP_Tickables);
}

void ULimenLyraLikeLoadingScreenBackend::TickLoadingScreen(float DeltaTime)
{
	if (!CurrentLoadingScreenSettings.IsValid())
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
	
	if (ShouldShowLoadingScreen() && !IsLoadingScreenActive())
	{
		Cache.SecondsShown = 0;
		DisplayLoadingScreen();
		Cache.bIsLoadingScreenNotifiedToHide = false;
	}
	else if (!ShouldShowLoadingScreen() && IsLoadingScreenActive() && !Cache.bIsLoadingScreenNotifiedToHide)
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

void ULimenLyraLikeLoadingScreenBackend::HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName)
{
	for (const TTuple<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>& MapLoadingScreen : *LoadingScreenData)
	{
		if (MapName.Contains(MapLoadingScreen.Key.GetLongPackageName()) &&
			MapName.Contains(MapLoadingScreen.Key.GetAssetName()))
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

void ULimenLyraLikeLoadingScreenBackend::HandlePostLoadMap(UWorld* World)
{
	Cache.bIsPreLoadingLevel = false;
	CurrentLoadingScreenSettings.Reset();
	GEngine->ForceGarbageCollection(true);
}

void ULimenLyraLikeLoadingScreenBackend::DisplayLoadingScreen()
{
	if (!CurrentLoadingScreenSettings.IsValid()) { return; }
	
	const TSubclassOf<ULimenLoadingScreenWidget> WidgetClass = CurrentLoadingScreenSettings->GetLoadingScreenWidgetClass();
	if (!WidgetClass) { return; }
	
	check(!LoadingScreenWidget.IsValid())
	
	UUserWidget* Instance = UUserWidget::CreateWidgetInstance(*GetWorld()->GetGameInstance(), WidgetClass, NAME_None);
	LoadingScreenWidget = CastChecked<ULimenLoadingScreenWidget>(Instance);
	LoadingScreenWidget->ShowWidget();
	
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

void ULimenLyraLikeLoadingScreenBackend::HideLoadingScreen()
{	
	Cache.bIsLoadingScreenNotifiedToHide = true;
	if (LoadingScreenWidget.IsValid())
	{
		LoadingScreenWidget->HideWidget(false);
		LoadingScreenWidget.Reset();
	}
}

bool ULimenLyraLikeLoadingScreenBackend::ShouldShowLoadingScreen() const
{
	if (Cache.SecondsShown < CurrentLoadingScreenSettings->GetMinimumDisplayTimeSeconds())
	{
		return true;
	}
	if (Cache.bIsPreLoadingLevel)
	{
		return true;
	}

#if !WITH_EDITOR
	if (FShaderPipelineCache::NumPrecompilesRemaining() > 0)
	{
		return true;
	}
#endif

	for (const ULevelStreaming* StreamingLevel : GetWorld()->GetStreamingLevels())
	{
		if (StreamingLevel->IsStreamingStatePending())
		{
			return true;
		}
	}

	Cache.PostCompletedSecondsShown += GetWorld()->GetDeltaSeconds();
	if (Cache.PostCompletedSecondsShown < CurrentLoadingScreenSettings->GetPostCompleteDisplayTime())
	{
		return true;
	}

	Cache.PostCompletedSecondsShown = 0.f;
	return false;
}

void ULimenLyraLikeLoadingScreenBackend::BlockInput()
{
	if (!InputPreProcessor.IsValid())
	{
		InputPreProcessor = MakeShared<FLimenLoadingScreenInputPreProcessor>();
	}
	
	check(InputPreProcessor.IsValid())
	FSlateApplication::Get().RegisterInputPreProcessor(InputPreProcessor, 0);
}

void ULimenLyraLikeLoadingScreenBackend::UnblockInput()
{
	if (InputPreProcessor.IsValid())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(InputPreProcessor);
	}
}

void ULimenLyraLikeLoadingScreenBackend::ChangePerformanceSettings(bool bEnablingLoadingScreen) const
{
	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	UGameViewportClient* GameViewportClient = GameInstance->GetGameViewportClient();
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

ULimenMoviePlayerLoadingScreenBackend::ULimenMoviePlayerLoadingScreenBackend()
{
}

void ULimenMoviePlayerLoadingScreenBackend::Initialize(
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData,
	TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen)
{
	// Super::Initialize(InLoadingScreenData, InDefaultLoadingScreen);
	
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

void ULimenMoviePlayerLoadingScreenBackend::Deinitialize()
{
	// Super::Deinitialize();
	
	if (IsMoviePlayerEnabled())
	{
		GetMoviePlayer()->OnMoviePlaybackStarted().Remove(Cache.MoviePlaybackStartedHandle);
		GetMoviePlayer()->OnMoviePlaybackFinished().Remove(Cache.MoviePlaybackFinishedHandle);
		
		FCoreUObjectDelegates::PreLoadMapWithContext.Remove(Cache.PreLoadMapWithContextHandle);
		FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(Cache.PostLoadMapWithWorldHandle);
		
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().OnPreTick().Remove(Cache.SlatePreTickHandle);
		}
	}
}

bool ULimenMoviePlayerLoadingScreenBackend::IsLoadingScreenActive() const
{
	return Cache.bIsActive;
}

int32 ULimenMoviePlayerLoadingScreenBackend::GetRemainingPSOs() const
{
	return static_cast<int32>(IsMoviePlayerEnabled() ? Cache.RemainingPSOs : 0u);
}

int32 ULimenMoviePlayerLoadingScreenBackend::GetTotalPSOs() const
{
	return static_cast<int32>(IsMoviePlayerEnabled() ? Cache.TotalPSOs : 0u);
}

ULimenLoadingScreenBackend::FPSOProgress& ULimenMoviePlayerLoadingScreenBackend::GetPSOProgressDelegate()
{
	// return Super::GetPSOProgressDelegate();
	return OnPSOProgressUpdated;
}

void ULimenMoviePlayerLoadingScreenBackend::HandleMoviePlaybackStarted()
{
	Cache.bIsActive = true;
	Cache.bSignaledPSOsDone = false;
}

void ULimenMoviePlayerLoadingScreenBackend::HandleMoviePlaybackFinished()
{
	Cache.bIsActive = false;
	Cache.bSignaledPSOsDone = false;

#if !WITH_EDITOR
	if (!FShaderPipelineCache::IsBatchingPaused())
	{
		FShaderPipelineCache::PauseBatching();
	}
#endif
	
	LoadingScreenWidget.Reset();
	CurrentLoadingScreenSettings.Reset();
}

void ULimenMoviePlayerLoadingScreenBackend::HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName)
{
	CurrentLoadingScreenSettings.Reset();
	
	for (const TTuple<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>& MapLoadingScreen : *LoadingScreenData)
	{
		if (MapName.Contains(MapLoadingScreen.Key.GetLongPackageName()) &&
			MapName.Contains(MapLoadingScreen.Key.GetAssetName()))
		{
			CurrentLoadingScreenSettings = TStrongObjectPtr(MapLoadingScreen.Value.LoadSynchronous());
			break;
		}
	}
	
	if (!CurrentLoadingScreenSettings.IsValid())
	{
		CurrentLoadingScreenSettings = TStrongObjectPtr(DefaultLoadingScreen->LoadSynchronous());
	}
	if (!CurrentLoadingScreenSettings.IsValid()) { return; }
	
	const TSubclassOf<ULimenLoadingScreenWidget> WidgetClass = CurrentLoadingScreenSettings->GetLoadingScreenWidgetClass();
	if (!WidgetClass)
	{
		CurrentLoadingScreenSettings.Reset();
		return;
	}
	
	check(!LoadingScreenWidget.IsValid())
	
	UUserWidget* Instance = UUserWidget::CreateWidgetInstance(*WorldContext.OwningGameInstance, WidgetClass, NAME_None);
	LoadingScreenWidget = TStrongObjectPtr(CastChecked<ULimenLoadingScreenWidget>(Instance));
	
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
	Attributes.WidgetLoadingScreen = LoadingScreenWidget->TakeWidget();
	Attributes.MinimumLoadingScreenDisplayTime = FMath::Max(0.0f, CurrentLoadingScreenSettings->GetMinimumDisplayTimeSeconds());
	Attributes.bAutoCompleteWhenLoadingCompletes = false;
	Attributes.bWaitForManualStop = true;
	Attributes.bAllowEngineTick = false;
	Attributes.bMoviesAreSkippable = false;
	Attributes.PlaybackType = EMoviePlaybackType::MT_Normal;

	GetMoviePlayer()->SetupLoadingScreen(Attributes);
}

void ULimenMoviePlayerLoadingScreenBackend::SlatePreTick(float DeltaTime)
{
	TickLoadingScreen(DeltaTime);
}

void ULimenMoviePlayerLoadingScreenBackend::TickLoadingScreen(float DeltaTime)
{
	if (!Cache.bIsActive || Cache.bSignaledPSOsDone || !IsInGameThread())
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
		if (CurrentRemaining > static_cast<uint32>(Cache.TotalPSOs))
		{
			Cache.TotalPSOs = CurrentRemaining;
		}
		
		Cache.RemainingPSOs = CurrentRemaining;
		OnPSOProgressUpdated.Broadcast(Cache.TotalPSOs, CurrentRemaining);
	}
	if (CurrentRemaining > 0)
	{
		return;
	}
#endif

	Cache.bSignaledPSOsDone = true;

	// Use ForceCompletion(), NOT StopMovie():
	// StopMovie() zeroes LastPlayTime and cuts off MinimumLoadingScreenDisplayTime.
	// ForceCompletion() sets bUserCalledFinish = true while preserving LastPlayTime.
	MoviePlayer->ForceCompletion();
}
