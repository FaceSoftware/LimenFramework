// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"
#include "UObject/Object.h"
#include "LimenLoadingScreenLiaison.generated.h"


class ULimenLoadingScreenWidget;
class ULimenLoadingScreenParameters;

UCLASS(Abstract)
class LIMENLEVELTRANSITIONS_API ULimenLoadingScreenLiaison : public UObject
{
	GENERATED_BODY()
	
public:
	DECLARE_MULTICAST_DELEGATE_TwoParams(FPSOProgress, int32 /* Total */, int32 /* Remaining */);
	DECLARE_MULTICAST_DELEGATE(FLoadingCompleted);
	virtual UWorld* GetWorld() const override;
	
	virtual void Initialize(TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData, TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen) PURE_VIRTUAL()
	virtual void Deinitialize() PURE_VIRTUAL()
	
	virtual bool IsLoadingScreenActive() const PURE_VIRTUAL(ULimenLoadingScreenBackend::IsLoadingScreenActive, return false; )
	virtual int32 GetRemainingPSOs() const PURE_VIRTUAL(ULimenLoadingScreenBackend::GetRemainingPSOs, return 0; )
	virtual int32 GetTotalPSOs() const PURE_VIRTUAL(ULimenLoadingScreenBackend::GetTotalPSOs, return 0; )
	virtual FPSOProgress& GetPSOProgressDelegate() PURE_VIRTUAL(ULimenLoadingScreenBackend::GetPSOProgressDelegate, static FPSOProgress Temp; return Temp; )
	virtual FLoadingCompleted& GetLoadingCompletedDelegate() PURE_VIRTUAL(ULimenLoadingScreenBackend::GetLoadingCompletedDelegate, static FLoadingCompleted Temp; return Temp; )
	virtual const ULimenLoadingScreenParameters* GetCurrentLoadingScreenParameters() const PURE_VIRTUAL(ULimenLoadingScreenBackend::GetCurrentLoadingScreenParameters, return nullptr; )
};

UCLASS()
class ULimenLyraLikeLoadingScreenLiaison : public ULimenLoadingScreenLiaison, public FTickableGameObject
{
	GENERATED_BODY()

public:
	ULimenLyraLikeLoadingScreenLiaison();
	
	virtual void Initialize(TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData, TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen) override;
	virtual void Deinitialize() override;
	virtual bool IsLoadingScreenActive() const override;
	virtual int32 GetRemainingPSOs() const override;
	virtual int32 GetTotalPSOs() const override;
	virtual FPSOProgress& GetPSOProgressDelegate() override;
	virtual FLoadingCompleted& GetLoadingCompletedDelegate() override;
	virtual const ULimenLoadingScreenParameters* GetCurrentLoadingScreenParameters() const override;
	
	virtual bool IsTickableWhenPaused() const override;
	virtual bool IsTickableInEditor() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	virtual void Tick(float DeltaTime) override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual TStatId GetStatId() const override;
	
protected:
	
private:
	friend struct FLimenLevelTransitionTestAccess;

	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* LoadingScreenData;
	TSoftObjectPtr<ULimenLoadingScreenParameters>* DefaultLoadingScreen;
	
	TStrongObjectPtr<ULimenLoadingScreenParameters> CurrentLoadingScreenSettings;
	TWeakObjectPtr<ULimenLoadingScreenWidget> LoadingScreenWidget;
	
	FPSOProgress OnPSOProgressUpdated;
	FLoadingCompleted OnLoadingCompleted;
	
	TSharedPtr<IInputProcessor> InputPreProcessor;
	
	mutable struct FCache
	{		
		float SecondsShown;
		float PostCompletedSecondsShown;
		
		uint32 TotalPSOs;
		uint32 PSOsLeft;
	
		uint8 bIsPreLoadingLevel : 1;
		uint8 bIsLoadingScreenNotifiedToHide : 1;
	}
	Cache{};
	
	void TickLoadingScreen(float DeltaTime);
	
	void HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName);
	void HandlePostLoadMap(UWorld* World);
	
	void DisplayLoadingScreen();
	void HideLoadingScreen();

	bool ShouldShowLoadingScreen() const;
	
	void BlockInput();
	void UnblockInput();

	void ChangePerformanceSettings(bool bEnablingLoadingScreen) const;
};

UCLASS()
class ULimenMoviePlayerLoadingScreenLiaison : public ULimenLoadingScreenLiaison
{
	GENERATED_BODY()
	
	class FSkipInputProcessor final : public IInputProcessor
	{
	public:
		explicit FSkipInputProcessor(TSet<FKey> InKeysToDismiss, TFunction<void()> InOnSkipRequested);

		virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override;
		virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override;
		virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override;
		virtual const TCHAR* GetDebugName() const override { return TEXT("ULimenMoviePlayerLoadingScreenLiaison::FSkipInputProcessor"); }

	private:
		TSet<FKey> KeysToDismiss;
		TFunction<void()> OnSkipRequested;
		
		bool ProcessKey(const FKey& InKey);
	};

public:
	ULimenMoviePlayerLoadingScreenLiaison();
	
	virtual void Initialize(TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData, TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen) override;
	virtual void Deinitialize() override;
	virtual bool IsLoadingScreenActive() const override;
	virtual int32 GetRemainingPSOs() const override;
	virtual int32 GetTotalPSOs() const override;
	virtual FPSOProgress& GetPSOProgressDelegate() override;
	virtual FLoadingCompleted& GetLoadingCompletedDelegate() override;
	virtual const ULimenLoadingScreenParameters* GetCurrentLoadingScreenParameters() const override;
	
private:
	friend struct FLimenLevelTransitionTestAccess;

	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* LoadingScreenData;
	TSoftObjectPtr<ULimenLoadingScreenParameters>* DefaultLoadingScreen;
	
	TStrongObjectPtr<ULimenLoadingScreenParameters> CurrentLoadingScreenSettings;
	TStrongObjectPtr<ULimenLoadingScreenWidget> LoadingScreenWidget;
	
	FPSOProgress OnPSOProgressUpdated;
	FLoadingCompleted OnLoadingCompleted;
	
	mutable struct FCache
	{
		FDelegateHandle PreLoadMapWithContextHandle;
		FDelegateHandle PostLoadMapWithWorldHandle;
		
		FDelegateHandle MoviePlaybackStartedHandle;
		FDelegateHandle MoviePlaybackFinishedHandle;
		
		FDelegateHandle SlatePreTickHandle;
		
		uint32 TotalPSOs = 0;
		uint32 RemainingPSOs = 0;
		uint32 TransitionId = 0;
		
		double StartTime = 0.0;
		
		uint8 bIsActive : 1 = false;
		uint8 bSignaledPSOsDone : 1 = false;
		uint8 bLoadingScreenHiding : 1 = false;
		
		TSharedPtr<FSkipInputProcessor> SkipInputProcessor;
	}
	Cache;
	
	void HandleMoviePlaybackStarted();
	void HandleMoviePlaybackFinished();
	
	void HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName);
	
	void SlatePreTick(float DeltaTime);
	
	void TickLoadingScreen(float DeltaTime);
	
	void HandleSkipRequested();
	void BeginHideAndComplete();
};
