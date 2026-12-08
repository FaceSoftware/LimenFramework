// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenGameModeBase.h"
#include "LimenLobbyGameMode.generated.h"

/** Game mode for a lobby that handles player arrival after the base login flow. */
UCLASS()
class LIMENGAMEFRAMEWORK_API ALimenLobbyGameMode : public ALimenGameModeBase
{
	GENERATED_BODY()

public:
	/** Handles a player after successful login to the lobby. */
	virtual void OnPostLogin(AController* NewPlayer) override;
};
