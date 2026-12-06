// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SaveGames/LimenSaveData.h"
#include "SavesHandlers/LimenSavesHandler.h"
#include "LimenWorldSaveTestTypes.generated.h"

UCLASS(Transient)
class ALimenWorldSaveTestActor : public AActor, public ILimenSaveObjectInterface
{
	GENERATED_BODY()

public:
	ALimenWorldSaveTestActor();
	UPROPERTY(SaveGame)
	int32 Value = 0;
	UPROPERTY(SaveGame)
	FString RunId;
	int32 LoadedNotifications = 0;
	virtual bool ShouldSaveData() const override { return true; }
	virtual bool ShouldLoadData() const override { return true; }
	virtual FName GetUniqueDeterministicId() const override { return FName(*RunId); }
	virtual void PreDataSaved() override {}
	virtual void PostDataSaved() override {}
	virtual void PreDataLoaded() override {}
	virtual void PostDataLoaded() override { ++LoadedNotifications; }
};

UCLASS(Transient)
class ULimenWorldSaveTestHandler : public ULimenSavesHandler
{
	GENERATED_BODY()

public:
	UPROPERTY(SaveGame)
	TArray<FActorSaveData> Actors;
	virtual bool SaveDataFrom(UWorld* World) override;
	virtual bool LoadDataTo(UWorld* World) override;
};