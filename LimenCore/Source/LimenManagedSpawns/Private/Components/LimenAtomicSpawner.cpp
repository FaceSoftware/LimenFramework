// Copyright Face Software. All Rights Reserved.


#include "Components/LimenAtomicSpawner.h"

#include "Kismet/KismetMathLibrary.h"
#include "Subsystems/LimenGlobalRandomStreamSubsystem.h"


ULimenAtomicSpawner::ULimenAtomicSpawner()
{
	PrimaryComponentTick.bCanEverTick = false;
	bAutoActivate = true;

	SpawnParams.Instigator = nullptr;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	BodyInstance.SetResponseToAllChannels(ECR_Ignore);
	BodyInstance.SetCollisionEnabled(ECollisionEnabled::Type::NoCollision, false);
}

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
		
		AActor* SpawnedActor = World->SpawnActor(Class, &SpawnLocation, &FRotator::ZeroRotator);
		if (IsValid(SpawnedActor))
		{
			Result.Push(SpawnedActor);
			SpawnedActors.Push(SpawnedActor);
			if (bSnapToFloor) SnapToFloor(SpawnedActor);
		}
	}

	return Result;
}

bool ULimenAtomicSpawner::IsTagCompatible(const FName& Test) const
{
	if (ComponentTags.IsEmpty() && Test.IsNone())
	{
		return true;
	}

	return ComponentTags.Contains(Test);
}

int32 ULimenAtomicSpawner::GetSpawnedItemsCount() const
{
	return SpawnedActors.Num();
}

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

ALimenAtomicSpawnerActor::ALimenAtomicSpawnerActor(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;
	
	AtomicSpawnerComponent = CreateDefaultSubobject<ULimenAtomicSpawner>(TEXT("AtomicSpawnerComponent"));
	RootComponent = AtomicSpawnerComponent;
}

