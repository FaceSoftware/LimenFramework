// Copyright Face Software. All Rights Reserved.


/**
 * @file
 * Atomic spawner volume implementation: random in-bounds spawning, tag matching and floor snapping.
 */

#include "Components/LimenAtomicSpawner.h"

#include "Kismet/KismetMathLibrary.h"
#include "Subsystems/LimenGlobalRandomStreamSubsystem.h"


/** @brief Disables collision and initializes always-spawn actor parameters. */
ULimenAtomicSpawner::ULimenAtomicSpawner()
{
	PrimaryComponentTick.bCanEverTick = false;
	bAutoActivate = true;

	SpawnParams.Instigator = nullptr;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	BodyInstance.SetResponseToAllChannels(ECR_Ignore);
	BodyInstance.SetCollisionEnabled(ECollisionEnabled::Type::NoCollision, false);
}

/** @brief Spawns actors at random points in the bounds and optionally snaps successful spawns to the floor. */
TArray<AActor*> ULimenAtomicSpawner::SpawnItem(const TSubclassOf<AActor>& Class, const int32 Amount, const bool bSnapToFloor)
{
	TArray<AActor*> Result;

	UWorld* World = GetWorld();
	if (!IsActive() || !IsValid(Class.Get()) || !IsValid(World) || Amount <= 0)
	{
		return Result;
	}

	ULimenGlobalRandomStreamSubsystem* Random = ULimenGlobalRandomStreamSubsystem::Get();
	if (!IsValid(Random))
	{
		return Result;
	}
	const FRandomStreamRef RandomStream = Random->GetGlobalRandomStream();
	const FBoxSphereBounds SpawnBounds = GetLocalBounds().TransformBy(GetComponentTransform());

	for (int i = 0; i < Amount; ++i)
	{
		const FVector SpawnLocation = SpawnBounds.Origin + UKismetMathLibrary::RandomPointInBoundingBoxFromStream(RandomStream.Get(), FVector::ZeroVector, SpawnBounds.BoxExtent);
		
		AActor* SpawnedActor = World->SpawnActor(Class, &SpawnLocation, &FRotator::ZeroRotator, SpawnParams);
		if (IsValid(SpawnedActor))
		{
			Result.Push(SpawnedActor);
			SpawnedActors.Push(SpawnedActor);
			if (bSnapToFloor) SnapToFloor(SpawnedActor);
		}
	}

	return Result;
}

/** @brief Checks whether the requested tag matches the component tags, including the untagged case. */
bool ULimenAtomicSpawner::IsTagCompatible(const FName& Test) const
{
	if (ComponentTags.IsEmpty() && Test.IsNone())
	{
		return true;
	}

	return ComponentTags.Contains(Test);
}

/** @brief Returns the number of successfully spawned actors recorded by this component. */
int32 ULimenAtomicSpawner::GetSpawnedItemsCount() const
{
	return SpawnedActors.Num();
}

/** @brief Traces downward from an actor and positions its bounds just above the first blocking surface. */
void ULimenAtomicSpawner::SnapToFloor(AActor* Item) const
{
	if (!IsValid(Item) || !IsValid(GetWorld()))
	{
		return;
	}

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Item);
	QueryParams.bTraceComplex = true;
	QueryParams.bIgnoreBlocks = false;
	QueryParams.bIgnoreTouches = false;
	QueryParams.MobilityType = EQueryMobilityType::Any;

	const FCollisionResponseParams ResponseParams(ECollisionResponse::ECR_Block);

	const FVector Start = Item->GetActorLocation();
	const FVector End = Start + (FVector::DownVector * 1000);

	if (FHitResult Hit;
		GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Camera, QueryParams, ResponseParams))
	{
		const FBox BoundingBox = Item->GetComponentsBoundingBox(false, true);
		const FVector SnappedLocation = Hit.Location + FVector(0.0, 0.0, BoundingBox.GetExtent().Z + UE_DOUBLE_KINDA_SMALL_NUMBER);
		Item->SetActorLocation(SnappedLocation, false, nullptr, ETeleportType::ResetPhysics);
	}

	/*
	if (FHitResult Hit;
		GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Camera, QueryParams, ResponseParams))
	{
		const FVector SnappedLocation = Hit.Location + Hit.ImpactNormal * 0.1f;
		Item->SetActorLocation(SnappedLocation, false, nullptr, ETeleportType::ResetPhysics);
		// Item->SetActorLocationAndRotation(SnappedLocation, Hit.ImpactNormal.ToOrientationRotator(), false, nullptr, ETeleportType::ResetPhysics);
	}
	*/
}

/** @brief Creates the atomic spawner component and assigns it as the actor root. */
ALimenAtomicSpawnerActor::ALimenAtomicSpawnerActor(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;
	
	AtomicSpawnerComponent = CreateDefaultSubobject<ULimenAtomicSpawner>(TEXT("AtomicSpawnerComponent"));
	RootComponent = AtomicSpawnerComponent;
}

