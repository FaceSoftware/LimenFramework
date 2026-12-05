// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "LimenListenForKeyInput.generated.h"


struct FKey;
enum class EKeyEvent : uint8;

DECLARE_DYNAMIC_DELEGATE(FListenForKeyInputDelegate);

/**
 * 
 */
UCLASS()
class LIMENCORE_API ULimenListenForKeyInput : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, meta=(WorldContext="WorldContext"))
	static ULimenListenForKeyInput* ListenForKeyInput(UObject* WorldContext, APlayerController* InPlayerController, const FKey& InKey, float InTimeout, FListenForKeyInputDelegate OnKeyPressed, FListenForKeyInputDelegate OnWrongKeyPressed, FListenForKeyInputDelegate OnTimeout);

	virtual void Activate() override;
	virtual void BeginDestroy() override;

private:
	TWeakObjectPtr<APlayerController> PlayerController;
	TWeakObjectPtr<UWorld> ListeningWorld;
	bool bActivated = false;
	bool bCompleted = false;
	FKey Key;
	FDelegateHandle WorldTickHandle;
	FDelegateHandle WorldCleanupHandle;
	float Timeout;
	bool bUseTimeout;
	FListenForKeyInputDelegate OnKeyPressed;
	FListenForKeyInputDelegate OnWrongKeyPressed;
	FListenForKeyInputDelegate OnTimeout;
	void Complete(const FListenForKeyInputDelegate& Callback);
	void WorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources);

	virtual void WorldTick(UWorld* World, ELevelTick LevelTick, float DeltaTime);
};
