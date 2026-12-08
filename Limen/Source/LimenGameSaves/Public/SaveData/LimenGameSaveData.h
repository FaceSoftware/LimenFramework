// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SaveGames/LimenSaveData.h"
#include "LimenGameSaveData.generated.h"

/** Save-game payload containing registered handler data and the saved game level. */
UCLASS()
class LIMENGAMESAVES_API ULimenGameSaveData : public ULimenSaveData
{
	GENERATED_BODY()

public:
	/** Serialized actor/object records collected by the configured save handlers. */
	UPROPERTY(SaveGame)
	TArray<FObjectSaveData> StoredSaveHandlers;
	/** Index of the game level associated with this save. */
	UPROPERTY(SaveGame)
	int32 GameLevelIndex;
};
