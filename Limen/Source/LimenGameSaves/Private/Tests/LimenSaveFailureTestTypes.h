// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "SavesHandlers/LimenSavesHandler.h"
#include "LimenSaveFailureTestTypes.generated.h"

UCLASS(Transient)
class ULimenSaveFailureTestHandler : public ULimenSavesHandler
{
	GENERATED_BODY()

public:
	int32 Value = 17;
	int32 CompletedLoads = 0;

	virtual void Serialize(FArchive& Ar) override
	{
		Super::Serialize(Ar);
		if (Ar.IsSaveGame()) { Ar << Value; }
	}

	virtual void PostDataLoaded() override { ++CompletedLoads; }
	virtual bool LoadDataTo(UWorld* World) override { return true; }
};

UCLASS(Transient)
class ULimenUnrelatedSaveTestData : public USaveGame
{
	GENERATED_BODY()
};

UCLASS(Transient)
class ULimenSaveWorkloadTestHandler : public ULimenSavesHandler
{
	GENERATED_BODY()

public:
	UPROPERTY(SaveGame)
	TArray<uint8> Payload;
	UPROPERTY(SaveGame)
	int32 HandlerIndex = 0;
};