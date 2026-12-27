// Copyright © 2024 FaceSoftware. All rights reserved.


#include "FireMethods/LimenWeaponFireMethod.h"

#include "Components/LimenDamageComponent.h"
#include "DamageTypes/LimenDamageType.h"
#include "AISystem.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Actors/LimenWeapon.h"
#include "Components/DecalComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/HitResult.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "LogMacros/LimenLogMacros.h"
#include "Perception/AIPerceptionSystem.h"
#include "Perception/AISense_Damage.h"


void ULimenWeaponFireMethod::Initialize()
{
}

void ULimenWeaponFireMethod::Deinitialize()
{
}

void ULimenWeaponFireMethod::ProcessFire(AController* InController, APawn* InPawn, ALimenWeapon* InWeapon, const uint64 InShotsToSimulate)
{
	// Either we have authority or this is a client simulation
	check((InWeapon && InWeapon->HasAuthority()) || (InController && InController->IsLocalPlayerController()))
	
	check(InController)
	check(InPawn)
	check(InWeapon)
	check(InShotsToSimulate > 0)
}

ULimenLineTraceFireMethod::ULimenLineTraceFireMethod() : Super(), FTickableGameObject(ETickableTickType::Never)
{
	bDebugMode = false;
	TraceChannel = ECollisionChannel::ECC_Visibility;
	DecalSize = FVector(5.f);
	DecalLifetime = 10.f;
	BulletTracerSpeed = 5000.f;
	TracerLifetimeSeconds = 0.5f;
}

void ULimenLineTraceFireMethod::Initialize()
{
	Super::Initialize();
	
	SetTickableTickType(ETickableTickType::Conditional);
}

void ULimenLineTraceFireMethod::Deinitialize()
{
	Super::Deinitialize();
	for (FTracerData& Data : Tracers) { if (IsValid(Data.Tracer)) { Data.Tracer->DestroyComponent(); } }
	Tracers.Empty();
	
	SetTickableTickType(ETickableTickType::Never);
}

void ULimenLineTraceFireMethod::ProcessFire(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon, const uint64 ShotsToSimulate)
{
	if (!IsValid(Controller) || !IsValid(Pawn) || !IsValid(Weapon) || !GetWorld() || ShotsToSimulate == 0) { return; }
	Super::ProcessFire(Controller, Pawn, Weapon, ShotsToSimulate);

	FVector Start;
	FRotator Rotation;
	if (!Weapon->GetFiringLocationAndDirection(Start, Rotation))
	{
		return;
	}

	const FVector End = Start + Rotation.Vector() * Weapon->GetWeaponRange();

	FCollisionQueryParams Params;
	Params.AddIgnoredSourceObject(Weapon);
	Params.AddIgnoredSourceObject(Weapon->GetOwner());
	Params.bTraceComplex = true;
	Params.TraceTag = TEXT("WeaponBullet");

	TArray<FHitResult> OutHits;
	GetWorld()->LineTraceMultiByChannel(OutHits, Start, End, TraceChannel, Params);

	float CurrentDamageWithFalloff = Weapon->GetBaseDamage();
	uint16 DamageCount = 0;

	UAISystem* AISystem = Cast<UAISystem>(GetWorld()->GetAISystem());
	UAIPerceptionSystem* AIPerceptionSystem = AISystem ? AISystem->GetPerceptionSystem() : nullptr;

	TArray<AActor*> HitActors;
	HitActors.Reserve(OutHits.Num());

	FDamageParameters DamageParams;
	
	const float ImpactDamageFalloffMultiplier = Weapon->GetImpactDamageFalloffMultiplier();
	const float DistanceDamageFalloffMultiplier = Weapon->GetDistanceDamageFalloffMultiplier();
	const float WeaponRange = Weapon->GetWeaponRange();

	for (int i = 0; i < OutHits.Num(); ++i)
	{
		// Prevent hitting the same actor twice
		AActor* ActorHit = OutHits[i].GetActor();
		if (!ActorHit || HitActors.Contains(ActorHit)) continue;

		ULimenDamageComponent* DamageComponent = ActorHit->GetComponentByClass<ULimenDamageComponent>();
		if (!DamageComponent) continue;


		float F = ImpactDamageFalloffMultiplier;
		uint64 N = ShotsToSimulate;
		if (F != 1.f)
		{
			DamageParams.DamageValue = CurrentDamageWithFalloff * (1 - FMath::Pow(F, N)) / (1 - F);
		}
		else
		{
			DamageParams.DamageValue = CurrentDamageWithFalloff * N;
		}

		if (WeaponRange > 0.f)
		{
			DamageParams.DamageValue *= FMath::Lerp(1.f, DistanceDamageFalloffMultiplier,
				FMath::Clamp(OutHits[i].Distance / WeaponRange, 0.f, 1.f));
		}

		DamageParams.HitBoneName = OutHits[i].BoneName;
		DamageParams.HitComponent = OutHits[i].Component;
		DamageParams.DamageDirection = (Start - OutHits[i].ImpactPoint).Rotation();
		DamageParams.DamageDirection.Normalize();
		
		DamageComponent->ApplyDamage(Controller, Weapon, Weapon->GetDamageType(), DamageParams);


		const FAIDamageEvent AIDamageEvent(ActorHit, Weapon, DamageParams.DamageValue,
			OutHits[i].ImpactPoint);

		if (AIPerceptionSystem) AIPerceptionSystem->OnEvent(AIDamageEvent);

		CurrentDamageWithFalloff *= ImpactDamageFalloffMultiplier;
		HitActors.Push(ActorHit);
		DamageCount++;
	}

	const FHitResult* BlockingHit = OutHits.FindByPredicate([](const FHitResult& Hit) { return Hit.bBlockingHit; });
	const FVector TracerEnd = BlockingHit ? FVector(BlockingHit->ImpactPoint) : End;
	FVector LastImpactPoint = End;

	if (!OutHits.IsEmpty())
	{
		const FHitResult& LastHit = OutHits[OutHits.Num() - 1];
		LastImpactPoint = LastHit.ImpactPoint;

		if (LastHit.GetComponent() && LastHit.GetComponent()->IsA<UStaticMeshComponent>() && BulletHoleDecalMaterial)
		{
			const FRotator ImpactSurfaceOrientation = LastHit.ImpactNormal.Rotation();
			Multicast_SpawnBulletDecal(LastImpactPoint, ImpactSurfaceOrientation);
		}
	}

	if (BulletTracer)
	{
		Multicast_SpawnBulletTracer(Weapon, TracerEnd);
	}


	if (bDebugMode)
	{
		DrawDebugLine(GetWorld(), Start, End, FColor::Red, false, 3.f);
		LIMEN_LOG(LogLimen, Log, this, TEXT("Hit detected: Hit %d objects, %d of them could take damage"), OutHits.Num(), DamageCount);
	}
}

void ULimenLineTraceFireMethod::Tick(const float DeltaTime)
{
	if (!FMath::IsFinite(DeltaTime) || DeltaTime < 0.f) { return; }
	for (int32 i = Tracers.Num() - 1; i >= 0; --i)
	{
		auto& [Tracer, Lifetime, Direction, RemainingDistance] = Tracers[i];
		if (!IsValid(Tracer)) { Tracers.RemoveAt(i, EAllowShrinking::No); continue; }

		if (Lifetime == 0.f)
		{
			Lifetime += DeltaTime;
			continue;
		}

		const float Step = FMath::Min(BulletTracerSpeed * DeltaTime, RemainingDistance);
		const FVector NewLocation = Tracer->GetComponentLocation() + Direction * Step;
		Tracer->SetWorldLocation(NewLocation);
		RemainingDistance -= Step;
    	
		Lifetime += DeltaTime;
		if (RemainingDistance <= 0.f || Lifetime >= TracerLifetimeSeconds)
		{
			Tracer->DestroyComponent();
			Tracer = nullptr;
			Tracers.RemoveAt(i, EAllowShrinking::No);
		}
	}
}

ETickableTickType ULimenLineTraceFireMethod::GetTickableTickType() const
{
	return ETickableTickType::Conditional;
}

bool ULimenLineTraceFireMethod::IsTickable() const
{
	return !HasAnyFlags(RF_ClassDefaultObject) && !Tracers.IsEmpty();
}

TStatId ULimenLineTraceFireMethod::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(ULimenLineTraceFireMethod, STATGROUP_Tickables);
}

bool ULimenLineTraceFireMethod::IsTickableWhenPaused() const
{
	return false;
}

bool ULimenLineTraceFireMethod::IsTickableInEditor() const
{
	return false;
}

UWorld* ULimenLineTraceFireMethod::GetTickableGameObjectWorld() const
{
	return GetWorld();
}

void ULimenLineTraceFireMethod::Multicast_SpawnBulletTracer_Implementation(const ALimenWeapon* Weapon, const FVector& End)
{
	if (!BulletTracer || !IsValid(Weapon)) return;

	FVector Start;
	FRotator ViewRotation;
	if (!Weapon->GetFiringLocationAndDirection(Start, ViewRotation)) return;

	const FVector ToEnd = End - Start;
	const FVector Direction = ToEnd.GetSafeNormal();

	FTracerData Data;
	Data.Tracer = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(),BulletTracer.Get(),
																			Start, Direction.Rotation(),
																			FVector::OneVector, false);
	if (!Data.Tracer) return;

	Data.Direction = Direction;
	Data.RemainingDistance = static_cast<float>(ToEnd.Size());
	Tracers.Push(Data);
}

void ULimenLineTraceFireMethod::Multicast_SpawnBulletDecal_Implementation(const FVector& Location,
																		  const FRotator& Orientation)
{
	UDecalComponent* Decal = UGameplayStatics::SpawnDecalAtLocation(GetWorld(),
				BulletHoleDecalMaterial.Get(), DecalSize, Location, Orientation,
				DecalLifetime);
	if (Decal)
	{
		Decal->SetFadeScreenSize(0.001f);
	}
}
