// Copyright Face Software. All Rights Reserved.


/**
 * @file
 * Dynamic spawner implementations: a timer-driven base component and a ranged
 * navigation-point variant that spawns actors facing back toward the center.
 */

#include "Components/LimenDynamicSpawnerComponent.h"

#include "NavigationSystem.h"
#include "Kismet/KismetMathLibrary.h"


/** @brief Initializes the repeating spawn interval, retry limit and actor cap. */
ULimenDynamicSpawnerComponent::ULimenDynamicSpawnerComponent()
{
	SpawnInterval = 1;
	MaxSpawnRetries = 0;
	MaxSpawns = 20;
}

/** @brief Starts the repeating spawn callback, requiring that no timer is active. */
void ULimenDynamicSpawnerComponent::StartTimer()
{
	checkf(!GetWorld()->GetTimerManager().IsTimerActive(SpawnTimerHandle), TEXT("Cannot start an active timer"));
	GetWorld()->GetTimerManager().SetTimer(SpawnTimerHandle, this, &ThisClass::Wrapper_TrySpawn, SpawnInterval, true);
}

/** @brief Clears the repeating spawn timer, requiring that it is active. */
void ULimenDynamicSpawnerComponent::StopTimer()
{
	checkf(GetWorld()->GetTimerManager().IsTimerActive(SpawnTimerHandle), TEXT("Cannot stop an inactive timer"));
	GetWorld()->GetTimerManager().ClearTimer(SpawnTimerHandle);
}

/** @brief Reports whether the repeating spawn timer is active. */
bool ULimenDynamicSpawnerComponent::IsTimerActive() const
{
	return GetWorld()->GetTimerManager().IsTimerActive(SpawnTimerHandle);
}

/** @brief Reports whether a class to spawn has been configured. */
bool ULimenDynamicSpawnerComponent::IsActorSet() const
{
	return ClassToSpawn != nullptr;
}

/** @brief Destroys all still-valid actors recorded by the component. */
void ULimenDynamicSpawnerComponent::DespawnAllActors()
{
	for (TWeakObjectPtr<AActor>& Actor : GetSpawnedActors())
	{
		if (Actor.IsValid())
		{
			Actor->Destroy();
		}
	}
}

/** @brief Returns the weak references recorded for spawned actors. */
TArray<TWeakObjectPtr<AActor>> ULimenDynamicSpawnerComponent::GetSpawnedActors()
{
	return SpawnedActors;
}

/** @brief Default spawn-policy hook, which permits each timer attempt. */
bool ULimenDynamicSpawnerComponent::ShouldSpawn()
{
	return true;
}

/** @brief Default transform hook, which spawns at the component origin. */
bool ULimenDynamicSpawnerComponent::GetSpawnTransform(FTransform& OutTransform)
{
	OutTransform = FTransform::Identity;
	return true;
}

/** @brief Supplies default actor spawn parameters using always-spawn collision handling. */
FActorSpawnParameters ULimenDynamicSpawnerComponent::GetSpawnParameters()
{
	FActorSpawnParameters OutParams;
	OutParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return OutParams;
}

/** @brief Retries spawn-transform generation, spawns one actor and stops at the configured cap. */
void ULimenDynamicSpawnerComponent::Wrapper_TrySpawn()
{
	checkf(ClassToSpawn != nullptr, TEXT("Invalid class to spawn"));

	if (SpawnedActors.Num() >= MaxSpawns)
	{
		StopTimer();
		return;
	}

	if (!ShouldSpawn())
	{
		return;
	}

	const int32 Attempts = MaxSpawnRetries < 0 ? 1 : MaxSpawnRetries + 1;
	FTransform SpawnTransform;
	bool bFoundTransform = false;
	for (int32 Attempt = 0; Attempt < Attempts && !bFoundTransform; ++Attempt)
	{
		bFoundTransform = GetSpawnTransform(SpawnTransform);
	}

	if (!bFoundTransform)
	{
		return;
	}

	const FActorSpawnParameters SpawnParameters = GetSpawnParameters();

	const TWeakObjectPtr<AActor> NewActor = GetWorld()->SpawnActor(ClassToSpawn, &SpawnTransform, SpawnParameters);
	check(NewActor != nullptr);
	SpawnedActors.Push(NewActor);
}

#pragma region ULimenRangedDynamicSpawner

// The deprecated class still has to be implemented without warning about itself.
PRAGMA_DISABLE_DEPRECATION_WARNINGS

/** @brief Initializes both configured spawn radius bounds to zero. */
ULimenRangedDynamicSpawner::ULimenRangedDynamicSpawner()
{
	MinSpawnRange = 0;
	MaxSpawnRange = 0;
}

/** @brief Chooses a reachable navigation point within range and faces it toward the spawn center. */
bool ULimenRangedDynamicSpawner::GetSpawnTransform(FTransform& OutTransform)
{
	const UNavigationSystemV1* NavSystem = CastChecked<UNavigationSystemV1>(GetWorld()->GetNavigationSystem());

	const FVector Center = GetSpawnCenter();
	FNavLocation OutLocation;
	if (!NavSystem->GetRandomReachablePointInRadius(Center, MaxSpawnRange, OutLocation))
	{
		return false;
	}

	OutTransform.SetLocation(OutLocation.Location);
	OutTransform.SetRotation(UKismetMathLibrary::FindLookAtRotation(OutLocation.Location, Center).Quaternion());
	OutTransform.SetScale3D(FVector::OneVector);

	return true;
}

/** @brief Returns the world origin as the default ranged-spawn center. */
FVector ULimenRangedDynamicSpawner::GetSpawnCenter()
{
	return FVector::ZeroVector;
}

PRAGMA_ENABLE_DEPRECATION_WARNINGS

#pragma endregion ULimenRangedDynamicSpawner
