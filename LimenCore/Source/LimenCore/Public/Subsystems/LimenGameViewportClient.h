// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameViewportClient.h"
#include "LimenGameViewportClient.generated.h"


/** @brief Multicast delegate broadcasting character input received by the viewport. */
DECLARE_MULTICAST_DELEGATE_OneParam(FCharInputEvent, const TCHAR);
/** @brief Multicast delegate broadcasting key input events received by the viewport. */
DECLARE_MULTICAST_DELEGATE_OneParam(FKeyInputEvent, const FInputKeyEventArgs&);

/**
 * @brief Game viewport client that re-broadcasts raw key and character input as Limen delegates.
 */
UCLASS()
class LIMENCORE_API ULimenGameViewportClient : public UGameViewportClient
{
	GENERATED_BODY()

public:
	/** @brief Broadcast on every character input received by the viewport. */
	FCharInputEvent OnCharInput;
	/** @brief Broadcast on every key input event received by the viewport. */
	FKeyInputEvent OnKeyInput;

	/** @brief Forwards the key event to OnKeyInput after the parent handles it; returns the parent result. */
	virtual bool InputKey(const FInputKeyEventArgs& EventArgs) override;
	/** @brief Forwards the character to OnCharInput after the parent handles it; returns the parent result. */
	virtual bool InputChar(FViewport* InViewport, int32 ControllerId, TCHAR Character) override;
};
