// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenGameplayManager.h"
#include "GameFramework/GameModeBase.h"
#include "LimenGameModeBase.generated.h"


class ALimenPlayerControllerBase;
class ALimenGameplayManager;
class ALimenGameStateBase;

/** Broadcast when the game pause state changes; true means paused. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FGamePauseDelegate, bool, bIsPaused);

/** Base game mode that manages gameplay managers, pause notifications, and player-state ticking. */
UCLASS(Blueprintable)
class LIMENGAMEFRAMEWORK_API ALimenGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	/** Broadcast when the game pause state changes; true means paused. */
	UPROPERTY(BlueprintAssignable)
	FGamePauseDelegate OnGamePauseStateChanged;

	/** Creates the default Limen gameplay classes and configures paused ticking. */
	explicit ALimenGameModeBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	/** Initializes the game and configures gameplay managers and initial level streaming. */
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	/** Adds a joining player's state to the game state's player registry. */
	virtual void PostLogin(APlayerController* NewPlayer) override;
	/** Removes a departing player's state from the game state's player registry. */
	virtual void Logout(AController* Exiting) override;
	/** Pauses the game and broadcasts the changed pause state on success. */
	virtual bool SetPause(APlayerController* PC, FCanUnpause CanUnpauseDelegate = FCanUnpause()) override;
	/** Clears the game pause and broadcasts the changed pause state on success. */
	virtual bool ClearPause() override;
	/** Ticks the game state and its player states. */
	virtual void Tick(float DeltaSeconds) override;
	
	/** Returns the Limen game state, asserting when it is unavailable. */
	ALimenGameStateBase* GetLimenGameState();
	/** Finds the first registered manager castable to the requested manager type. */
	template<typename T>
	T* GetManager() const
	{
		static_assert(TIsDerivedFrom<T, ALimenGameplayManager>::IsDerived);
		for (auto& [Class, ManagerWeakPtr] : ManagersList)
		{
			if (T* ManagerPtr = Cast<T>(ManagerWeakPtr.Get()); UNLIKELY(ManagerPtr))
			{
				return ManagerPtr;
			}
		}
		return nullptr;
	}
	/** Finds a registered manager matching the requested class and casts it to the requested type. */
	template<typename T>
	T* GetManager(const TSubclassOf<ALimenGameplayManager>& ManagerClass) const
	{
		static_assert(TIsDerivedFrom<T, ALimenGameplayManager>::IsDerived);
		
		for (auto& [Class, ManagerWeakPtr] : ManagersList)
		{
			if (UNLIKELY(ManagerWeakPtr.IsValid() && ManagerWeakPtr->IsA(ManagerClass)))
			{
				return Cast<T>(ManagerWeakPtr.Get());
			}
		}
		return nullptr;
	}
	/** Returns all registered managers castable to the requested manager type. */
	template<typename T>
	TArray<T*> GetManagers() const
	{
		static_assert(TIsDerivedFrom<T, ALimenGameplayManager>::IsDerived);
		
		TArray<T*> FoundManagers;
		for (auto& [Class, ManagerWeakPtr] : ManagersList)
		{
			if constexpr (std::is_same_v<T, ALimenGameplayManager>)
			{
				if (ManagerWeakPtr.IsValid())
				{
					FoundManagers.Push(ManagerWeakPtr.Get());
				}
			}
			else if (T* ManagerPtr = Cast<T>(ManagerWeakPtr.Get()))
			{
				FoundManagers.Push(ManagerPtr);
			}
		}
		return FoundManagers;
	}
	/** Calls reset on each registered gameplay manager. */
	void ResetManagers();
	
	/** Registers an actor with all registered managers of the requested type. */
	template<typename ManagerClass>
	void RegisterActorWithManager(AActor* Actor, const FGameplayTag& Id)
	{
		static_assert(TIsDerivedFrom<ManagerClass, ALimenGameplayManager>::IsDerived);
		for (ALimenGameplayManager* ManagerPtr : GetManagers<ManagerClass>())
		{
			ManagerPtr->NotifyActorRegistry(Id, Actor);
		}
	}
	/** Registers an actor with every registered gameplay manager. */
	void RegisterActorWithManager(AActor* Actor, const FGameplayTag& Id);
	
protected:
	/** Soft classes of gameplay managers to spawn during game initialization. */
	UPROPERTY(EditDefaultsOnly, Category="Classes")
	TSet<TSoftClassPtr<ALimenGameplayManager>> ManagersClassList;
	
	/** Whether to flush level streaming after initial manager setup. */
	UPROPERTY(EditDefaultsOnly, Category="Level Streaming")
	bool bFullyFlushLevelStreamingAtStart;
	
	/** Performs play-time initialization for this game mode. */
	virtual void BeginPlay() override;
	/** Adds the traveling player's state to the player registry after seamless travel. */
	virtual void InitSeamlessTravelPlayer(AController* NewController) override;
	
	/**
	 * Hook called from InitGame after the initial level-streaming flush. Runs before actors BeginPlay,
	 * and only when bFullyFlushLevelStreamingAtStart is enabled.
	 */
	virtual void InitialLevelStreamingComplete();
	/** Updates the game state and delegates per-player updates. */
	virtual void TickGameState(AGameStateBase* InGameState, float DeltaSeconds);
	/** Per-player update hook invoked from the game-mode tick. */
	virtual void TickPlayerState(APlayerState* InPlayerState, float DeltaSeconds);

private:
	/** Live manager instances indexed by their classes. */
	TMap<TSubclassOf<ALimenGameplayManager>, TWeakObjectPtr<ALimenGameplayManager>> ManagersList;
	/** Cached Limen game state. */
	TWeakObjectPtr<ALimenGameStateBase> LimenGameState;
	
	/** Binds and records gameplay managers placed directly in the level. */
	virtual void SetupManuallyPlacedManagers();
	/** Loads, spawns, binds, and records the configured manager classes. */
	virtual void SpawnManagers();
};
