// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Tests/LimenProceduralMapTestTypes.h"
#include "Components/LimenMeshInstanceBuilder.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "LimenTransientContentTestTypes.generated.h"

/** @brief Test map data holding the world-space origins of generated rooms. */
UCLASS(Transient, NotBlueprintable)
class ULimenTransientContentMap : public ULimenProceduralMap
{
	GENERATED_BODY()

public:
	/** @brief Origins of the rooms to be built as world content. */
	TArray<FVector> RoomOrigins;
};

/** @brief Test algorithm generating a grid of rooms with cooperative cancellation support. */
UCLASS(Transient, NotBlueprintable)
class ULimenTransientContentAlgorithm : public ULimenMapAlgorithm
{
	GENERATED_BODY()

public:
	/** @brief Shared state used by tests to observe worker behavior and synchronize gates. */
	TSharedPtr<FLimenAlgorithmThreadState, ESPMode::ThreadSafe> State = MakeShared<FLimenAlgorithmThreadState, ESPMode::ThreadSafe>();
	/** @brief Wall-clock seconds spent inside GenerateMap. */
	double GenerationSeconds = 0;
	/** @brief Returns the transient test map class. */
	virtual TSubclassOf<ULimenProceduralMap> GetGeneratedMapClass() const override { return ULimenTransientContentMap::StaticClass(); }

protected:
	/** @brief Generates room origins from the seeded parameters, honoring cancellation requests. */
	virtual void GenerateMap(const UProceduralMapParameters* MapParameters, ULimenProceduralMap* OutGeneratedMap) override;
};

/** @brief Test manager running a callback from BeginPlay, while the builder is still spawning it. */
UCLASS(Transient, NotBlueprintable)
class ALimenReentrantMapManager : public ALimenProceduralMapManager
{
	GENERATED_BODY()

public:
	/** @brief Invoked from BeginPlay when set. */
	static inline TFunction<void()> OnBeginPlay;

protected:
	/** @brief Runs the configured callback. */
	virtual void BeginPlay() override
	{
		Super::BeginPlay();
		if (OnBeginPlay) { OnBeginPlay(); }
	}
};

/** @brief Test parameters controlling room generation for transient content tests. */
UCLASS(Transient, NotBlueprintable)
class ULimenTransientContentParameters : public UProceduralMapParameters
{
	GENERATED_BODY()

public:
	/** @brief Seed for the deterministic room placement random stream. */
	int32 Seed = 12345;
	/** @brief Number of rooms to generate. */
	int32 RoomCount = 4;
	/** @brief Instance grid side length used to build each room shell. */
	int32 RoomSide = 3;
	/** @brief When true, GenerateMap blocks until cancellation is requested or times out. */
	bool bWaitForCancellation = false;

	/** @brief Mesh used to fill the generated rooms. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> Mesh;

	/** @brief Manager class spawned for built maps. */
	TSubclassOf<ALimenProceduralMapManager> ManagerClass = ALimenProceduralMapManager::StaticClass();

	/** @brief Returns the transient test algorithm class. */
	virtual TSubclassOf<ULimenMapAlgorithm> GetGenerationAlgorithm() const override { return ULimenTransientContentAlgorithm::StaticClass(); }
	/** @brief Returns the configured manager class. */
	virtual TSubclassOf<ALimenProceduralMapManager> GetManagerClass() const override { return ManagerClass; }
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

/** @brief Test mesh component filling a room with a shell of static mesh instances. */
UCLASS(Transient, NotBlueprintable)
class ULimenTransientRoomMesh : public ULimenMeshInstanceBuilder
{
	GENERATED_BODY()

public:
	/** @brief Configures the component with the given mesh and instance grid side length. */
	void Configure(UStaticMesh* Mesh, int32 Side)
	{
		SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetStaticMesh(Mesh);
		GenerationParams.Length = Mesh->GetBoundingBox().GetSize() * Side;
	}
};

/** @brief Test builder spawning transient room actors for generated maps. */
UCLASS(Transient, NotBlueprintable)
class ALimenTransientContentBuilder : public ALimenProceduralMapBuilder
{
	GENERATED_BODY()

public:
	/** @brief Room actors spawned per built map, keyed by map id. */
	TMap<FGuid, TArray<TWeakObjectPtr<AActor>>> Content;

protected:
	/** @brief Spawns one room actor per generated origin; fails the build if any spawn fails. */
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

	/** @brief Destroys all room actors belonging to the map and reports success. */
	virtual void StartDestroyingMap(const FGuid& MapId, const FMapBuildCallback& FinishCallback) override
	{
		if (TArray<TWeakObjectPtr<AActor>>* Actors = Content.Find(MapId))
		{
			for (const TWeakObjectPtr<AActor>& Actor : *Actors) { if (Actor.IsValid()) { Actor->Destroy(); } }
		}
		Content.Remove(MapId);
		FinishCallback(true, GetMapData(MapId));
	}

	/** @brief Destroys any remaining room actors before the builder ends play. */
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