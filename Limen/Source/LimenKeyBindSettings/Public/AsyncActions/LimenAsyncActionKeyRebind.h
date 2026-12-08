// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "EnhancedActionKeyMapping.h"
#include "Actors/LimenGameplayManager.h"
#include "Engine/CancellableAsyncAction.h"
#include "Engine/TimerHandle.h"
#include "UMG/LimenGenericModalWidget.h"
#include "LimenAsyncActionKeyRebind.generated.h"


class ALimenInputListener;
enum class ELimenInputMode : uint8;
class ULimenGenericModalWidget;
class ALimenPlayerControllerBase;

/** Blueprint async action that listens for a replacement key until input or timeout. */
UCLASS()
class LIMENKEYBINDSETTINGS_API ULimenAsyncActionKeyRebind : public UBlueprintAsyncActionBase, public FTickableGameObject
{
	GENERATED_BODY()

public:
	/** Delegate type for reporting a captured replacement mapping. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKeyPressed, const FEnhancedActionKeyMapping&, PressedKey);
	/** Broadcasts the updated mapping when a key is pressed. */
	UPROPERTY(BlueprintAssignable)
	FOnKeyPressed OnKeyPressed;
	/** Delegate type for reporting that the rebind timed out. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FTimeoutDelegate);
	/** Broadcasts when the key-rebind timeout expires. */
	UPROPERTY(BlueprintAssignable)
	FTimeoutDelegate OnTimeout;
	
	/** Creates the key-rebind action. */
	ULimenAsyncActionKeyRebind();

	/** Restores controller state and clears delegate bindings before destruction. */
	virtual void BeginDestroy() override;
	/** Starts listening for replacement input and presents the modal prompt. */
	virtual void Activate() override;

	/** Creates an async action that waits for a new key for the specified duration. */
	UFUNCTION(BlueprintCallable, Category = "Key binds", meta=(WorldContext="InWorldContext"))
	static ULimenAsyncActionKeyRebind* RebindKey(UObject* InWorldContext, ALimenPlayerControllerBase* PlayerController,
		FEnhancedActionKeyMapping KeyMapping, const float InTimeoutTime);

#pragma region FTickableGameObject

	/** Whether ticking continues while the game is paused. */
	virtual bool IsTickableWhenPaused() const override;
	/** Whether this action may tick in editor worlds. */
	virtual bool IsTickableInEditor() const override;
	/** Returns the world associated with this tickable action. */
	virtual UWorld* GetTickableGameObjectWorld() const override;
	/** Advances timeout tracking and refreshes the prompt. */
	virtual void Tick(const float DeltaTime) override;
	/** Returns the tickable's conditional tick policy. */
	virtual ETickableTickType GetTickableTickType() const override;
	/** Whether timeout tracking is currently active. */
	virtual bool IsTickable() const override;
	/** Returns the tick-stat identifier for this action. */
	virtual TStatId GetStatId() const override;

#pragma endregion

private:
	/** Localized title displayed while awaiting replacement input. */
	static const FText Title;
	/** Localized prompt containing the remaining timeout. */
	static const FText Content;
	/** Format token substituted with the remaining timeout. */
	static const FText TimeRemainingKeyword;
	/** World used to resolve the action's game context. */
	TWeakObjectPtr<UObject> WorldContext;
	/** Controller whose input mode is temporarily changed. */
	TWeakObjectPtr<ALimenPlayerControllerBase> PlayerController;
	/** Mapping being rebound; its key is replaced on successful capture. */
	FEnhancedActionKeyMapping KeyMapping;
	/** Maximum time to wait for a replacement key, in seconds. */
	float TimeoutTime;
	/** Parameters used to create and update the prompt modal. */
	FModalParams ModalParams;

	/** Modal prompt shown while waiting for replacement input. */
	UPROPERTY()
	TObjectPtr<ULimenGenericModalWidget> DisplayModal;
	/** Listener actor that captures the next key press. */
	UPROPERTY()
	TWeakObjectPtr<ALimenInputListener> InputListener;

	/** Input mode to restore when the action completes. */
	ELimenInputMode PreviousInputMode;

	/** Whether ticking is active while waiting for input. */
	bool bShouldTick;
	/** Elapsed time since listening started. */
	float TotalTickTime;
	/** Elapsed time since the modal was last refreshed. */
	float SecondCounter;

	/** Restores controller state and removes the prompt and listener. */
	void ResetStates(const bool bIsBeingDestroyed) const;
	/** Completes the action after the timeout expires. */
	void TimedOut();
	/** Refreshes the prompt with the current remaining time. */
	void UpdateModal();
};

UCLASS(NotBlueprintType, NotBlueprintable)
class ALimenInputListener : public ALimenGameplayManager
{
	GENERATED_BODY()

public:
	/** Broadcasts the key captured by this listener. */
	DECLARE_DELEGATE_OneParam(FKeyPressedDelegate, FKey /* PressedKey */);
	FKeyPressedDelegate OnKeyPressed;
	
	/** Enables input on the listener for the supplied player controller. */
	virtual void EnableInput(APlayerController* PlayerController) override;

private:
	/** Forwards a pressed key to the bound capture delegate. */
	void KeyPressed(FKey PressedKey);
	
};
