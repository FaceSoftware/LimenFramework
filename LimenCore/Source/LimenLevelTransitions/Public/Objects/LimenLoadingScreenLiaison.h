// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"
#include "Tickable.h"
#include "UObject/Object.h"
#include "UObject/StrongObjectPtr.h"
#include "LimenLoadingScreenLiaison.generated.h"


class ULimenLoadingScreenWidget;
class ULimenLoadingScreenParameters;

/**
 * @brief Abstract backend that drives loading screens during level transitions.
 * Concrete implementations (Lyra-like ticked widget or movie player) display and hide
 * the loading screen widget, track shader pipeline cache (PSO) progress and notify
 * when loading work is complete.
 */
UCLASS(Abstract)
class LIMENLEVELTRANSITIONS_API ULimenLoadingScreenLiaison : public UObject
{
	GENERATED_BODY()
	
public:
	/** @brief Delegate broadcast with PSO batching progress: total precompiles and how many remain. */
	DECLARE_MULTICAST_DELEGATE_TwoParams(FPSOProgress, int32 /* Total */, int32 /* Remaining */);
	/** @brief Delegate broadcast once loading work is complete and the screen may be hidden. */
	DECLARE_MULTICAST_DELEGATE(FLoadingCompleted);
	/** @brief Returns the world of the outer object, or nullptr when there is no outer. */
	virtual UWorld* GetWorld() const override;
	
	/**
	 * @brief Initializes the backend with the loading screen configuration.
	 * @param InLoadingScreenData Per-world loading screen parameters owned by the subsystem.
	 * @param InDefaultLoadingScreen Fallback parameters used when a world has no specific entry.
	 */
	virtual void Initialize(TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData, TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen) PURE_VIRTUAL()
	/** @brief Tears the backend down and releases all references to loading screen data. */
	virtual void Deinitialize() PURE_VIRTUAL()
	
	/** @brief Returns whether a loading screen is currently displayed. */
	virtual bool IsLoadingScreenActive() const PURE_VIRTUAL(ULimenLoadingScreenBackend::IsLoadingScreenActive, return false; )
	/** @brief Returns the number of PSO precompiles still remaining. */
	virtual int32 GetRemainingPSOs() const PURE_VIRTUAL(ULimenLoadingScreenBackend::GetRemainingPSOs, return 0; )
	/** @brief Returns the total number of PSO precompiles tracked for the current transition. */
	virtual int32 GetTotalPSOs() const PURE_VIRTUAL(ULimenLoadingScreenBackend::GetTotalPSOs, return 0; )
	/** @brief Returns the delegate broadcast with PSO batching progress updates. */
	virtual FPSOProgress& GetPSOProgressDelegate() PURE_VIRTUAL(ULimenLoadingScreenBackend::GetPSOProgressDelegate, static FPSOProgress Temp; return Temp; )
	/** @brief Returns the delegate broadcast when loading work completes. */
	virtual FLoadingCompleted& GetLoadingCompletedDelegate() PURE_VIRTUAL(ULimenLoadingScreenBackend::GetLoadingCompletedDelegate, static FLoadingCompleted Temp; return Temp; )
	/** @brief Returns the parameters of the loading screen currently in use, or nullptr if none. */
	virtual const ULimenLoadingScreenParameters* GetCurrentLoadingScreenParameters() const PURE_VIRTUAL(ULimenLoadingScreenBackend::GetCurrentLoadingScreenParameters, return nullptr; )
};

/**
 * @brief Input processor that requests skipping the loading screen on configured keys.
 * When KeysToDismiss is empty, any key or mouse button triggers the skip.
 */
class FLimenSkipInputProcessor final : public IInputProcessor
{
public:
	/**
	 * @param InKeysToDismiss Keys that request a skip; empty means any input skips.
	 * @param InOnSkipRequested Callback invoked when a dismiss input is detected.
	 */
	explicit FLimenSkipInputProcessor(TSet<FKey> InKeysToDismiss, TFunction<void()> InOnSkipRequested);

	/** @brief No-op; skipping is handled through key and mouse events only. */
	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override;
	/** @brief Requests a skip when a non-repeat key press matches the dismiss set. */
	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override;
	/** @brief Requests a skip when a non-repeat mouse button press matches the dismiss set. */
	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override;
	/** @brief Returns the debug name of this input processor. */
	virtual const TCHAR* GetDebugName() const override { return TEXT("FLimenSkipInputProcessor"); }

private:
	/** @brief Keys that request a skip; empty means any input skips. */
	TSet<FKey> KeysToDismiss;
	/** @brief Callback invoked when a dismiss input is detected. */
	TFunction<void()> OnSkipRequested;
	
	/** @brief Invokes the skip callback if the key is in the dismiss set (or the set is empty). */
	bool ProcessKey(const FKey& InKey);
};

/**
 * @brief Loading screen backend that ticks a UMG widget itself (Lyra-style approach).
 * Shows the widget while level streaming, PSO precompilation or async initializers are pending.
 * Once all work is done, Timed screens hide after their display times, Dismissable screens also
 * hide on a dismiss key, and Persistent screens hide only on a dismiss key.
 */
UCLASS()
class ULimenLyraLikeLoadingScreenLiaison : public ULimenLoadingScreenLiaison, public FTickableGameObject
{
	GENERATED_BODY()

public:
	/** @brief Constructor; ticking starts disabled and is enabled on Initialize. */
	ULimenLyraLikeLoadingScreenLiaison();
	
	/** @brief Stores the loading screen configuration and binds map load delegates. */
	virtual void Initialize(TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData, TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen) override;
	/** @brief Hides the widget, unbinds delegates and resets all cached state. */
	virtual void Deinitialize() override;
	/** @brief Returns whether the loading screen widget is valid and visible. */
	virtual bool IsLoadingScreenActive() const override;
	/** @brief Returns the cached number of remaining PSO precompiles. */
	virtual int32 GetRemainingPSOs() const override;
	/** @brief Returns the cached total number of PSO precompiles. */
	virtual int32 GetTotalPSOs() const override;
	/** @brief Returns the PSO progress delegate. */
	virtual FPSOProgress& GetPSOProgressDelegate() override;
	/** @brief Returns the loading completed delegate. */
	virtual FLoadingCompleted& GetLoadingCompletedDelegate() override;
	/** @brief Returns the parameters of the currently selected loading screen, or nullptr. */
	virtual const ULimenLoadingScreenParameters* GetCurrentLoadingScreenParameters() const override;
	
	/** @brief Keeps ticking while the game is paused so the loading screen can still update. */
	virtual bool IsTickableWhenPaused() const override;
	/** @brief Does not tick in the editor. */
	virtual bool IsTickableInEditor() const override;
	/** @brief Ticks against the liaison's world. */
	virtual UWorld* GetTickableGameObjectWorld() const override;
	/** @brief Drives the loading screen show/hide state machine. */
	virtual void Tick(float DeltaTime) override;
	/** @brief Always conditional; IsTickable gates actual ticking. */
	virtual ETickableTickType GetTickableTickType() const override;
	/** @brief Only ticks while a loading screen is active. */
	virtual bool IsTickable() const override;
	/** @brief Returns the stat id used for tick profiling. */
	virtual TStatId GetStatId() const override;
	
protected:
	
private:
	friend struct FLimenLevelTransitionTestAccess;

	/** @brief Per-world loading screen parameters owned by the subsystem; not owned by this object. */
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* LoadingScreenData;
	/** @brief Fallback loading screen parameters owned by the subsystem; not owned by this object. */
	TSoftObjectPtr<ULimenLoadingScreenParameters>* DefaultLoadingScreen;
	
	/** @brief Parameters of the loading screen selected for the current transition. */
	TStrongObjectPtr<ULimenLoadingScreenParameters> CurrentLoadingScreenSettings;
	/** @brief The currently displayed loading screen widget, if any. */
	TWeakObjectPtr<ULimenLoadingScreenWidget> LoadingScreenWidget;
	
	/** @brief Broadcasts PSO batching progress updates. */
	FPSOProgress OnPSOProgressUpdated;
	/** @brief Broadcast once the current transition's loading work completes. */
	FLoadingCompleted OnLoadingCompleted;
	
	/** @brief Input preprocessor that swallows input (except releases) while the loading screen is up. */
	TSharedPtr<IInputProcessor> InputPreProcessor;
	
	/** @brief Cached state for the current transition, reset between transitions. */
	mutable struct FCache
	{		
		/** @brief Seconds the loading screen has been shown during this transition. */
		float SecondsShown;
		/** @brief Seconds shown after loading completed, used for the post-complete display time. */
		float PostCompletedSecondsShown;
		
		/** @brief Total PSO precompiles tracked for this transition. */
		uint32 TotalPSOs;
		/** @brief Number of PSO precompiles still remaining. */
		uint32 PSOsLeft;
	
		/** @brief True while a map is being preloaded (PreLoadMap fired, PostLoadMap not yet). */
		uint8 bIsPreLoadingLevel : 1;
		/** @brief True once the screen has been told to hide, preventing duplicate hide handling. */
		uint8 bIsLoadingScreenNotifiedToHide : 1;
		/** @brief True when the last evaluation found no pending loading work. */
		uint8 bWorkComplete : 1;
		/** @brief True once a dismiss input was received after the work completed. */
		uint8 bSkipRequested : 1;
		/** @brief True once the loading completed delegate was broadcast for this transition. */
		uint8 bCompletionNotified : 1;
	}
	Cache{};
	
	/** @brief Updates PSO progress and shows/hides the widget based on pending work. */
	void TickLoadingScreen(float DeltaTime);
	
	/** @brief Selects loading screen parameters for the map about to load and primes the display. */
	void HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName);
	/** @brief Marks the post-load phase finished and forces a garbage collection. */
	void HandlePostLoadMap(UWorld* World);
	
	/** @brief Creates and shows the loading screen widget for the current parameters. */
	void DisplayLoadingScreen();
	/** @brief Hides the widget and broadcasts the loading completed delegate if not already done. */
	void HideLoadingScreen();
	/** @brief Broadcasts the loading completed delegate at most once per transition. */
	void NotifyLoadingCompleted();

	/** @brief Determines whether the loading screen should currently be shown. */
	bool ShouldShowLoadingScreen() const;
	
	/** @brief Registers an input preprocessor that swallows player input and detects dismiss keys. */
	void BlockInput();
	/** @brief Unregisters the input-swallowing preprocessor, if any, and flushes pressed keys. */
	void UnblockInput();
	/** @brief Records a dismiss request; ignored while loading work is pending. */
	void HandleSkipRequested();

	/** @brief Toggles world rendering and high-priority streaming to match the loading screen state. */
	void ChangePerformanceSettings(bool bEnablingLoadingScreen) const;
};

/**
 * @brief Loading screen backend that delegates presentation to the engine MoviePlayer.
 * Sets up a loading screen widget before map load, then drives PSO precompilation,
 * async initializers and minimum display time from Slate's pre-tick while the movie plays.
 */
UCLASS()
class ULimenMoviePlayerLoadingScreenLiaison : public ULimenLoadingScreenLiaison
{
	GENERATED_BODY()

public:
	/** @brief Constructor. */
	ULimenMoviePlayerLoadingScreenLiaison();
	
	/** @brief Binds movie playback and map load delegates when the MoviePlayer is enabled. */
	virtual void Initialize(TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData, TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen) override;
	/** @brief Unbinds all delegates and resets the transition state. */
	virtual void Deinitialize() override;
	/** @brief Returns whether a movie player loading screen transition is active. */
	virtual bool IsLoadingScreenActive() const override;
	/** @brief Returns the remaining PSO precompiles, or 0 when the MoviePlayer is disabled. */
	virtual int32 GetRemainingPSOs() const override;
	/** @brief Returns the total PSO precompiles, or 0 when the MoviePlayer is disabled. */
	virtual int32 GetTotalPSOs() const override;
	/** @brief Returns the PSO progress delegate. */
	virtual FPSOProgress& GetPSOProgressDelegate() override;
	/** @brief Returns the loading completed delegate. */
	virtual FLoadingCompleted& GetLoadingCompletedDelegate() override;
	/** @brief Returns the parameters of the currently selected loading screen, or nullptr. */
	virtual const ULimenLoadingScreenParameters* GetCurrentLoadingScreenParameters() const override;
	
private:
	friend struct FLimenLevelTransitionTestAccess;

	/** @brief Per-world loading screen parameters owned by the subsystem; not owned by this object. */
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* LoadingScreenData;
	/** @brief Fallback loading screen parameters owned by the subsystem; not owned by this object. */
	TSoftObjectPtr<ULimenLoadingScreenParameters>* DefaultLoadingScreen;
	
	/** @brief Parameters of the loading screen selected for the current transition. */
	TStrongObjectPtr<ULimenLoadingScreenParameters> CurrentLoadingScreenSettings;
	/** @brief The loading screen widget handed to the MoviePlayer, if any. */
	TStrongObjectPtr<ULimenLoadingScreenWidget> LoadingScreenWidget;
	
	/** @brief Broadcasts PSO batching progress updates. */
	FPSOProgress OnPSOProgressUpdated;
	/** @brief Broadcast once the current transition's loading work completes. */
	FLoadingCompleted OnLoadingCompleted;
	
	/** @brief Cached state and delegate handles for the current transition. */
	mutable struct FCache
	{
		/** @brief Handle of the PreLoadMapWithContext binding. */
		FDelegateHandle PreLoadMapWithContextHandle;
		/** @brief Handle of the PostLoadMapWithWorld binding. */
		FDelegateHandle PostLoadMapWithWorldHandle;
		
		/** @brief Handle of the MoviePlayer playback-started binding. */
		FDelegateHandle MoviePlaybackStartedHandle;
		/** @brief Handle of the MoviePlayer playback-finished binding. */
		FDelegateHandle MoviePlaybackFinishedHandle;
		
		/** @brief Handle of the Slate pre-tick binding used to drive the transition. */
		FDelegateHandle SlatePreTickHandle;
		
		/** @brief Total PSO precompiles tracked for this transition. */
		uint32 TotalPSOs = 0;
		/** @brief Number of PSO precompiles still remaining. */
		uint32 RemainingPSOs = 0;
		/** @brief Monotonic id identifying the current transition; stale callbacks are ignored when it changes. */
		uint32 TransitionId = 0;
		
		/** @brief Platform time when the movie playback started, used for minimum display timing. */
		double StartTime = 0.0;
		
		/** @brief True while a loading screen transition is active. */
		uint8 bIsActive : 1 = false;
		/** @brief True once PSO and initializer work has been signaled complete for this transition. */
		uint8 bSignaledPSOsDone : 1 = false;
		/** @brief True while the hide animation/sequence is running, preventing duplicate hides. */
		uint8 bLoadingScreenHiding : 1 = false;
		
		/** @brief Input processor requesting skips, active when the screen can be dismissed. */
		TSharedPtr<FLimenSkipInputProcessor> SkipInputProcessor;
	}
	Cache;
	
	/** @brief Activates the transition and registers the skip input processor if dismissable. */
	void HandleMoviePlaybackStarted();
	/** @brief Deactivates the transition and releases the widget and parameters. */
	void HandleMoviePlaybackFinished();
	
	/** @brief Selects loading screen parameters for the map about to load and sets up the MoviePlayer screen. */
	void HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName);
	
	/** @brief Slate pre-tick hook that drives the transition state machine. */
	void SlatePreTick(float DeltaTime);
	
	/** @brief Drains PSO work, waits for initializers and enforces the minimum display time. */
	void TickLoadingScreen(float DeltaTime);
	
	/** @brief Begins hiding the screen when a skip input was requested and work is done. */
	void HandleSkipRequested();
	/** @brief Plays the hide animation (if any) then stops and force-completes the MoviePlayer. */
	void BeginHideAndComplete();
};
