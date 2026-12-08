// Copyright Face Software. All Rights Reserved.


/**
 * @file
 * Atomic spawn manager implementation: distributes item sets across tag-matched
 * spawners while honoring per-spawner min/max caps and the global total.
 */

#include "Managers/LimenAtomicSpawnManager.h"

#include "EngineUtils.h"
#include "BlueprintLibraries/LimenCoreStatics.h"
#include "BlueprintLibraries/LimenGlobalRandomStreamUtils.h"
#include "Components/LimenAtomicSpawner.h"


/** @brief Initializes the default actor class, spawn counts and disabled floor snapping. */
FAtomicSpawnParameters::FAtomicSpawnParameters()
{
	ActorClass = AActor::StaticClass();
	TotalAmount = 1;
	MaxAmountPerSpawner = 1;
	MinAmountPerSpawner = 1;
	SpawnedAmount = 0;

	bUseMaxAmountPerSpawner = true;
	bSnapToFloor = false;
}

/** @brief Constructs the manager; all spawn configuration is supplied by its properties or calls. */
ALimenAtomicSpawnManager::ALimenAtomicSpawnManager()
{
}

/** @brief Distributes each requested item set across compatible spawners and returns successful actors. */
TArray<AActor*> ALimenAtomicSpawnManager::SpawnItems(const TArray<FAtomicSpawnParameters>& ItemParameters)
{
	TArray<AActor*> Result;
#if WITH_EDITOR
	for (const FAtomicSpawnParameters& Param : ItemParameters)
	{
		if (const TArray<ULimenAtomicSpawner*> ItemSpawners = GetItemSpawners(Param.SpawnTag);
			!CanSpawnAllItems(Param, ItemSpawners))
		{
			const FString LogMessage = FString::Printf(TEXT("Unable to spawn all items of class: %s"), *GetNameSafe(Param.ActorClass.Get()));
			ULimenCoreStatics::LimenLog(this, LogMessage, ELogType::Error);
			return Result;
		}
	}
#endif

	for (FAtomicSpawnParameters& ItemParam : ULimenGlobalRandomStreamUtils::ShuffleArray(ItemParameters))
	{
		TArray<ULimenAtomicSpawner*> Spawners = GetItemSpawners(ItemParam.SpawnTag);
		if (!CanSpawnAllItems(ItemParam, Spawners) || ItemParam.TotalAmount <= 0)
		{
			continue;
		}
		
		TArray<ULimenAtomicSpawner*> ShuffledSpawners = ULimenGlobalRandomStreamUtils::ShuffleArray(Spawners);
		TMap<ULimenAtomicSpawner*, int32> SpawnedPerSpawner;
		// Distributes the item set across shuffled spawners in rounds, respecting per-spawner caps;
		// stops when the total is reached or a full round spawns nothing (all caps exhausted).
		while (ItemParam.SpawnedAmount < ItemParam.TotalAmount)
		{
			const int32 PreviousSpawnedAmount = ItemParam.SpawnedAmount;
			for (ULimenAtomicSpawner* Spawner : ShuffledSpawners)
			{
				if (!IsValid(Spawner) || !IsValid(Spawner->GetOwner()) || Spawner->GetOwner()->IsActorBeingDestroyed())
				{
					continue;
				}
				int32& SpawnedBySpawner = SpawnedPerSpawner.FindOrAdd(Spawner);
				int32 AmountToSpawn = GetAmountToSpawnForSingleSpawner(ItemParam);
				if (ItemParam.bUseMaxAmountPerSpawner)
				{
					AmountToSpawn = FMath::Min(AmountToSpawn, ItemParam.MaxAmountPerSpawner - SpawnedBySpawner);
				}
				if (AmountToSpawn <= 0) continue;

				TArray<AActor*> TempSpawned = Spawner->SpawnItem(ItemParam.ActorClass, AmountToSpawn, ItemParam.bSnapToFloor);

				for (AActor* const& Spawned : TempSpawned)
				{
					if (Spawned)
					{
						ItemParam.SpawnedAmount++;
						SpawnedBySpawner++;
						Result.Push(Spawned);	
					}
				}
				check(ItemParam.SpawnedAmount <= ItemParam.TotalAmount)
				if (ItemParam.SpawnedAmount == ItemParam.TotalAmount)
				{
					break;
				}
			}
			if (ItemParam.SpawnedAmount == PreviousSpawnedAmount)
			{
				break;
			}
		}
	}

	return Result;
}

/** @brief Spawns the manager's configured parameter sets. */
TArray<AActor*> ALimenAtomicSpawnManager::SpawnItems()
{
	return SpawnItems(SpawnParameters);
}

/** @brief Collects active, tag-compatible atomic spawners from actors in this world. */
TArray<ULimenAtomicSpawner*> ALimenAtomicSpawnManager::GetItemSpawners(const FName& SpawnerTag) const
{
	TArray<ULimenAtomicSpawner*> Spawners;
	Spawners.Reserve(128);

	TActorRange<AActor> Range(GetWorld(), AActor::StaticClass(), EActorIteratorFlags::SkipPendingKill);
	for (const AActor* Actor : Range)
	{
		if (Actor->IsActorBeingDestroyed())
		{
			continue;
		}

		TInlineComponentArray<ULimenAtomicSpawner*> SpawnerComponents;
		Actor->GetComponents<ULimenAtomicSpawner>(SpawnerComponents);

		for (ULimenAtomicSpawner* Spawner : SpawnerComponents)
		{
			if (IsValid(Spawner) && Spawner->IsActive() && Spawner->IsTagCompatible(SpawnerTag))
			{
				Spawners.Push(Spawner);
			}
		}
	}
	
	return Spawners;
}

/** @brief Chooses a randomized per-spawner amount bounded by remaining demand and configured limits. */
int32 ALimenAtomicSpawnManager::GetAmountToSpawnForSingleSpawner(const FAtomicSpawnParameters& Params)
{
	if (Params.SpawnedAmount >= Params.TotalAmount)
	{
		return 0;
	}

	check(!Params.bUseMaxAmountPerSpawner || Params.MaxAmountPerSpawner >= Params.MinAmountPerSpawner)

	const int32 MinAmount = Params.MinAmountPerSpawner;
	const int32 MaxAmount = Params.bUseMaxAmountPerSpawner 
		? Params.MaxAmountPerSpawner
		: MinAmount + 1;

	const int32 RandomAmount = ULimenGlobalRandomStreamSubsystem::Get()->RandomIntRange(
		MinAmount, MaxAmount);

	return FMath::Min(RandomAmount, Params.TotalAmount - Params.SpawnedAmount);
}

/** @brief Sums the requested total across all parameter sets. */
int32 ALimenAtomicSpawnManager::GetTargetItemCount(const TArray<FAtomicSpawnParameters>& Params)
{
	int32 Target = 0;
	for (const FAtomicSpawnParameters& Param : Params)
	{
		Target += Param.TotalAmount;
	}
	return Target;
}

/** @brief Checks whether a request and its matching spawners satisfy basic total and maximum constraints. */
bool ALimenAtomicSpawnManager::CanSpawnAllItems(const FAtomicSpawnParameters& Param,
                                              const TArray<ULimenAtomicSpawner*>& Spawners)
{
	if (Param.TotalAmount == 0)
	{
		return true;
	}
	if (Param.TotalAmount < 0 || !Param.ActorClass || Spawners.IsEmpty())
	{
		return false;
	}
	if (Param.MinAmountPerSpawner <= 0 ||
		(Param.bUseMaxAmountPerSpawner && Param.MaxAmountPerSpawner < Param.MinAmountPerSpawner))
	{
		return false;
	}

	const float TotalItemsFloat = static_cast<float>(Param.TotalAmount);
	const float SpawnersCountFloat = static_cast<float>(Spawners.Num());
	const int32 ItemsPerSpawner = FMath::CeilToInt(TotalItemsFloat / SpawnersCountFloat);
	if (Param.bUseMaxAmountPerSpawner && ItemsPerSpawner > Param.MaxAmountPerSpawner)
	{
		return false;
	}

	return true;
}
