// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Tests/LimenProceduralMapTestTypes.h"
#include "Components/LimenMeshInstanceBuilder.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "LimenTransientContentTestTypes.generated.h"

UCLASS(Transient, NotBlueprintable)
class ULimenTransientContentMap : public ULimenProceduralMap
{
	GENERATED_BODY()

public:
	TArray<FVector> RoomOrigins;
};

UCLASS(Transient, NotBlueprintable)
class ULimenTransientContentAlgorithm : public ULimenMapAlgorithm
{
	GENERATED_BODY()

public:
	TSharedPtr<FLimenAlgorithmThreadState, ESPMode::ThreadSafe> State = MakeShared<FLimenAlgorithmThreadState, ESPMode::ThreadSafe>();
	double GenerationSeconds = 0;
	virtual TSubclassOf<ULimenProceduralMap> GetGeneratedMapClass() const override { return ULimenTransientContentMap::StaticClass(); }

protected:
	virtual void GenerateMap(const UProceduralMapParameters* MapParameters, ULimenProceduralMap* OutGeneratedMap) override;
};

UCLASS(Transient, NotBlueprintable)
class ULimenTransientContentParameters : public UProceduralMapParameters
{
	GENERATED_BODY()

public:
	int32 Seed = 12345;
	int32 RoomCount = 4;
	int32 RoomSide = 3;
	bool bWaitForCancellation = false;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> Mesh;

	virtual TSubclassOf<ULimenMapAlgorithm> GetGenerationAlgorithm() const override { return ULimenTransientContentAlgorithm::StaticClass(); }
};

inline void ULimenTransientContentAlgorithm::GenerateMap(const UProceduralMapParameters* MapParameters, ULimenProceduralMap* OutGeneratedMap)
{
	const double Start = FPlatformTime::Seconds();
	const ULimenTransientContentParameters* Settings = CastChecked<ULimenTransientContentParameters>(MapParameters);
	ULimenTransientContentMap* Map = CastChecked<ULimenTransientContentMap>(OutGeneratedMap);
	State->bOffGameThread.Store(!IsInGameThread());
	++State->GenerationCount;
	FRandomStream Random(Settings->Seed);
	for (int32 Room = 0; Room < Settings->RoomCount && !IsCancellationRequested(); ++Room)
	{
		Map->RoomOrigins.Add(FVector(Room * 10000.0, Random.RandRange(-20, 20) * 100.0, 0));
	}
	GenerationSeconds = FPlatformTime::Seconds() - Start;
	if (Settings->bWaitForCancellation) { State->Release->Reset(); }
	State->Started->Trigger();
	if (Settings->bWaitForCancellation)
	{
		const double Deadline = FPlatformTime::Seconds() + 5.0;
		while (!IsCancellationRequested() && FPlatformTime::Seconds() < Deadline) { State->Release->Wait(1); }
		State->bObservedCancellation.Store(IsCancellationRequested());
		State->bTimedOut.Store(!IsCancellationRequested());
	}
	State->bFinished.Store(true);
}

UCLASS(Transient, NotBlueprintable)
class ULimenTransientRoomMesh : public ULimenMeshInstanceBuilder
{
	GENERATED_BODY()

public:
	void Configure(UStaticMesh* Mesh, int32 Side)
	{
		SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetStaticMesh(Mesh);
		GenerationParams.Length = Mesh->GetBoundingBox().GetSize() * Side;
	}
};

UCLASS(Transient, NotBlueprintable)
class ALimenTransientContentBuilder : public ALimenProceduralMapBuilder
{
	GENERATED_BODY()

public:
	TMap<FGuid, TArray<TWeakObjectPtr<AActor>>> Content;

protected:
	virtual void StartBuildingMap(const FGuid& MapId, const FMapBuildCallback& FinishCallback) override
	{
		ULimenTransientContentMap* Map = GetMapData<ULimenTransientContentMap>(MapId);
		const ULimenTransientContentParameters* Settings = GetMapGenerationParameters<ULimenTransientContentParameters>(MapId);
		if (!Map || !Settings || !Settings->Mesh || Settings->RoomSide < 2) { FinishCallback(false, nullptr); return; }
		TArray<TWeakObjectPtr<AActor>>& Actors = Content.FindOrAdd(MapId);
		for (const FVector& Origin : Map->RoomOrigins)
		{
			FActorSpawnParameters Spawn;
			Spawn.ObjectFlags |= RF_Transient;
			Spawn.Owner = this;
			AActor* Room = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), Origin, FRotator::ZeroRotator, Spawn);
			if (!Room)
			{
				for (const TWeakObjectPtr<AActor>& Actor : Actors) { if (Actor.IsValid()) { Actor->Destroy(); } }
				Content.Remove(MapId);
				FinishCallback(false, nullptr);
				return;
			}
			ULimenTransientRoomMesh* Mesh = NewObject<ULimenTransientRoomMesh>(Room, NAME_None, RF_Transient);
			Room->SetRootComponent(Mesh);
			Room->AddInstanceComponent(Mesh);
			Mesh->Configure(Settings->Mesh, Settings->RoomSide);
			Mesh->RegisterComponent();
			Room->SetActorLocation(Origin);
			Mesh->StartSpawningInstances();
			Actors.Add(Room);
		}
		FinishCallback(true, Map);
	}

	virtual void StartDestroyingMap(const FGuid& MapId, const FMapBuildCallback& FinishCallback) override
	{
		if (TArray<TWeakObjectPtr<AActor>>* Actors = Content.Find(MapId))
		{
			for (const TWeakObjectPtr<AActor>& Actor : *Actors) { if (Actor.IsValid()) { Actor->Destroy(); } }
		}
		Content.Remove(MapId);
		FinishCallback(true, GetMapData(MapId));
	}

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override
	{
		for (const auto& Entry : Content)
		{
			for (const TWeakObjectPtr<AActor>& Actor : Entry.Value) { if (Actor.IsValid()) { Actor->Destroy(); } }
		}
		Content.Empty();
		Super::EndPlay(EndPlayReason);
	}
};