// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SaveGames/LimenSaveData.h"
#include "SavesHandlers/LimenSavesHandler.h"
#include "LimenWorldSaveTestTypes.generated.h"

/** Test actor exposing save-interface state and load notifications. */
UCLASS(Transient)
class ALimenWorldSaveTestActor : public AActor, public ILimenSaveObjectInterface
{
	GENERATED_BODY()

public:
	/** Initializes the actor for world-save tests. */
	ALimenWorldSaveTestActor();
	/** Test value persisted with the actor. */
	UPROPERTY(SaveGame)
	int32 Value = 0;
	/** Per-run ID used to generate a deterministic save identifier. */
	UPROPERTY(SaveGame)
	FString RunId;
	/** Number of post-load notifications observed by this actor. */
	int32 LoadedNotifications = 0;
	/** Always permits this test actor to be saved. */
	virtual bool ShouldSaveData() const override { return true; }
	/** Always permits this test actor to be loaded. */
	virtual bool ShouldLoadData() const override { return true; }
	/** Returns the deterministic identifier derived from the run ID. */
	virtual FName GetUniqueDeterministicId() const override { return FName(*RunId); }
	/** Test implementation of the pre-save callback. */
	virtual void PreDataSaved() override {}
	/** Test implementation of the post-save callback. */
	virtual void PostDataSaved() override {}
	/** Test implementation of the pre-load callback. */
	virtual void PreDataLoaded() override {}
	/** Counts the post-load callback for test assertions. */
	virtual void PostDataLoaded() override { ++LoadedNotifications; }
};

/** Test handler that captures and restores actor save records in a world. */
UCLASS(Transient)
class ULimenWorldSaveTestHandler : public ULimenSavesHandler
{
	GENERATED_BODY()

public:
	/** Actor records collected from or applied to the test world. */
	UPROPERTY(SaveGame)
	TArray<FActorSaveData> Actors;
	/** Collects save records from the supplied test world. */
	virtual bool SaveDataFrom(UWorld* World) override;
	/** Applies the stored actor records to the supplied test world. */
	virtual bool LoadDataTo(UWorld* World) override;
};