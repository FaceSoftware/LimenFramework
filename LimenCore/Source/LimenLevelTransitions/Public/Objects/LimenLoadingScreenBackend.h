// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LimenLoadingScreenBackend.generated.h"


class ULimenLoadingScreenWidget;
class ULimenLoadingScreenParameters;

UCLASS(Abstract)
class LIMENLEVELTRANSITIONS_API ULimenLoadingScreenBackend : public UObject
{
	GENERATED_BODY()
	
public:
	DECLARE_MULTICAST_DELEGATE_TwoParams(FPSOProgress, int32 /* Total */, int32 /* Remaining */);
	
	virtual void Initialize(TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData, TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen) PURE_VIRTUAL()
	virtual void Deinitialize() PURE_VIRTUAL()
	
	virtual bool IsLoadingScreenActive() const PURE_VIRTUAL(ULimenLoadingScreenBackend::IsLoadingScreenActive, return false; )
	virtual int32 GetRemainingPSOs() const PURE_VIRTUAL(ULimenLoadingScreenBackend::GetRemainingPSOs, return 0; )
	virtual int32 GetTotalPSOs() const PURE_VIRTUAL(ULimenLoadingScreenBackend::GetTotalPSOs, return 0; )
	virtual FPSOProgress& GetPSOProgressDelegate() PURE_VIRTUAL(ULimenLoadingScreenBackend::GetPSOProgressDelegate, static FPSOProgress Temp; return Temp; )
};

UCLASS()
class ULimenLyraLikeLoadingScreenBackend : public ULimenLoadingScreenBackend, public FTickableGameObject
{
	GENERATED_BODY()

public:
	ULimenLyraLikeLoadingScreenBackend();
	
	virtual void Initialize(TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData, TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen) override;
	virtual void Deinitialize() override;
	virtual bool IsLoadingScreenActive() const override;
	virtual int32 GetRemainingPSOs() const override;
	virtual int32 GetTotalPSOs() const override;
	virtual FPSOProgress& GetPSOProgressDelegate() override;
	
	virtual bool IsTickableWhenPaused() const override;
	virtual bool IsTickableInEditor() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	virtual void Tick(float DeltaTime) override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual TStatId GetStatId() const override;
	
protected:
	
private:
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* LoadingScreenData;
	TSoftObjectPtr<ULimenLoadingScreenParameters>* DefaultLoadingScreen;
	
	TStrongObjectPtr<ULimenLoadingScreenParameters> CurrentLoadingScreenSettings;
	TWeakObjectPtr<ULimenLoadingScreenWidget> LoadingScreenWidget;
	
	FPSOProgress OnPSOProgressUpdated;
	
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
	Cache;
	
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
class ULimenMoviePlayerLoadingScreenBackend : public ULimenLoadingScreenBackend
{
	GENERATED_BODY()

public:
	ULimenMoviePlayerLoadingScreenBackend();
	
	virtual void Initialize(TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* InLoadingScreenData, TSoftObjectPtr<ULimenLoadingScreenParameters>* InDefaultLoadingScreen) override;
	virtual void Deinitialize() override;
	virtual bool IsLoadingScreenActive() const override;
	virtual int32 GetRemainingPSOs() const override;
	virtual int32 GetTotalPSOs() const override;
	virtual FPSOProgress& GetPSOProgressDelegate() override;
	
private:
	TMap<TSoftObjectPtr<UWorld>, TSoftObjectPtr<ULimenLoadingScreenParameters>>* LoadingScreenData;
	TSoftObjectPtr<ULimenLoadingScreenParameters>* DefaultLoadingScreen;
	
	TStrongObjectPtr<ULimenLoadingScreenParameters> CurrentLoadingScreenSettings;
	TStrongObjectPtr<ULimenLoadingScreenWidget> LoadingScreenWidget;
	
	FPSOProgress OnPSOProgressUpdated;
	
	mutable struct FCache
	{
		FDelegateHandle PreLoadMapWithContextHandle;
		FDelegateHandle PostLoadMapWithWorldHandle;
		
		FDelegateHandle MoviePlaybackStartedHandle;
		FDelegateHandle MoviePlaybackFinishedHandle;
		
		FDelegateHandle SlatePreTickHandle;
		
		uint32 TotalPSOs;
		uint32 RemainingPSOs;
		
		uint8 bIsActive : 1;
		uint8 bSignaledPSOsDone : 1;
	}
	Cache;
	
	void HandleMoviePlaybackStarted();
	void HandleMoviePlaybackFinished();
	
	void HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName);
	
	void SlatePreTick(float DeltaTime);
	
	void TickLoadingScreen(float DeltaTime);
};
