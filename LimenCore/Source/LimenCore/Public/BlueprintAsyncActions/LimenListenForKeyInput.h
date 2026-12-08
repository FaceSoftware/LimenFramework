// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "LimenListenForKeyInput.generated.h"


struct FKey;
enum class EKeyEvent : uint8;

/** @brief Delegate executed when a key-input listen operation finishes (success, wrong key, or timeout). */
DECLARE_DYNAMIC_DELEGATE(FListenForKeyInputDelegate);

/**
 * @brief Async action node that waits for a specific key press on the given player controller.
 *
 * Polls the player controller's input state each world tick and completes with OnKeyPressed when the
 * requested key is held down, OnWrongKeyPressed when any other key is pressed first, or OnTimeout when
 * the optional timeout elapses. The node destroys itself once completed.
 */
UCLASS()
class LIMENCORE_API ULimenListenForKeyInput : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	/**
	 * @brief Creates and activates the async listen-for-key action.
	 * @param WorldContext Object used to resolve the world the player controller belongs to.
	 * @param InPlayerController Controller whose input is polled for the key press.
	 * @param InKey Key to wait for.
	 * @param InTimeout Seconds before giving up; zero or negative disables the timeout.
	 * @param OnKeyPressed Executed when InKey is pressed.
	 * @param OnWrongKeyPressed Executed when a different key is pressed first.
	 * @param OnTimeout Executed when the timeout elapses without any qualifying press.
	 * @return The async action instance, or nullptr if the world context or controller was invalid.
	 */
	UFUNCTION(BlueprintCallable, meta=(WorldContext="WorldContext"))
	static ULimenListenForKeyInput* ListenForKeyInput(UObject* WorldContext, APlayerController* InPlayerController, const FKey& InKey, float InTimeout, FListenForKeyInputDelegate OnKeyPressed, FListenForKeyInputDelegate OnWrongKeyPressed, FListenForKeyInputDelegate OnTimeout);

	/** @brief Binds the world tick and cleanup delegates to begin polling for input. */
	virtual void Activate() override;
	/** @brief Removes the world delegates if the node is destroyed before completing. */
	virtual void BeginDestroy() override;

private:
	/** @brief Controller being polled for key presses. */
	TWeakObjectPtr<APlayerController> PlayerController;
	/** @brief World whose tick drives the polling and whose cleanup aborts the listen. */
	TWeakObjectPtr<UWorld> ListeningWorld;
	/** @brief Whether Activate() has run. */
	bool bActivated = false;
	/** @brief Whether a completion callback has already been executed. */
	bool bCompleted = false;
	/** @brief Key to wait for. */
	FKey Key;
	/** @brief Handle for the OnWorldTickStart delegate binding. */
	FDelegateHandle WorldTickHandle;
	/** @brief Handle for the OnWorldCleanup delegate binding. */
	FDelegateHandle WorldCleanupHandle;
	/** @brief Remaining seconds before timeout; only meaningful when bUseTimeout is true. */
	float Timeout;
	/** @brief Whether a positive timeout was supplied. */
	bool bUseTimeout;
	/** @brief Callback executed when the requested key is pressed. */
	FListenForKeyInputDelegate OnKeyPressed;
	/** @brief Callback executed when a different key is pressed first. */
	FListenForKeyInputDelegate OnWrongKeyPressed;
	/** @brief Callback executed when the timeout elapses. */
	FListenForKeyInputDelegate OnTimeout;
	/**
	 * @brief Finishes the listen: unbinds world delegates, executes the callback, and marks the node for destruction.
	 * @param Callback Completion callback to execute; may be unbound (e.g. when aborted by world cleanup).
	 */
	void Complete(const FListenForKeyInputDelegate& Callback);
	/** @brief Aborts the listen if the listening world is being cleaned up. */
	void WorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources);

	/** @brief Polls input state each tick: counts down the timeout and checks for the requested or any other key press. */
	virtual void WorldTick(UWorld* World, ELevelTick LevelTick, float DeltaTime);
};
