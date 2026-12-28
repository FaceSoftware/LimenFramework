// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "SavesHandlers/LimenSavesHandler.h"
#include "LimenSaveFailureTestTypes.generated.h"

/** Test save handler that tracks serialized state and load completion. */
UCLASS(Transient)
class ULimenSaveFailureTestHandler : public ULimenSavesHandler
{
	GENERATED_BODY()

public:
	/** Value persisted by the test handler's custom serializer. */
	int32 Value = 17;
	/** Number of load-completion callbacks observed. */
	int32 CompletedLoads = 0;

	/** Serializes the test value when processing save-game data. */
	virtual void Serialize(FArchive& Ar) override
	{
		Super::Serialize(Ar);
		if (Ar.IsSaveGame()) { Ar << Value; }
	}

	/** Records completion of a load operation. */
	virtual void PostDataLoaded() override { ++CompletedLoads; }
	/** Reports successful loading without requiring a world. */
	virtual bool LoadDataTo(UWorld* World) override { return true; }
};

/** Save-game object unrelated to the game-save payload, used in failure tests. */
UCLASS(Transient)
class ULimenUnrelatedSaveTestData : public USaveGame
{
	GENERATED_BODY()
};

/** Test handler carrying a configurable payload for save workload tests. */
UCLASS(Transient)
class ULimenSaveWorkloadTestHandler : public ULimenSavesHandler
{
	GENERATED_BODY()

public:
	/** Byte payload serialized to measure save workload behavior. */
	UPROPERTY(SaveGame)
	TArray<uint8> Payload;
	/** Index identifying this handler within a workload test. */
	UPROPERTY(SaveGame)
	int32 HandlerIndex = 0;
};