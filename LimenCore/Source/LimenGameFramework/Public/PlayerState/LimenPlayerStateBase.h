
// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "LimenPlayerStateBase.generated.h"


/** Base player state with a helper for checking local-player ownership. */
UCLASS()
class LIMENGAMEFRAMEWORK_API ALimenPlayerStateBase : public APlayerState
{
	GENERATED_BODY()

public:
	/** Constructs the player state. */
	explicit ALimenPlayerStateBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** Returns whether this player state belongs to a local player controller. */
	bool IsLocalPlayerState() const;
	
protected:


private:
};
