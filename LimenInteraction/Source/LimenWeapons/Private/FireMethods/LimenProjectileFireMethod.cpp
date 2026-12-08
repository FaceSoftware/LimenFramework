// Fill out your copyright notice in the Description page of Project Settings.


#include "FireMethods/LimenProjectileFireMethod.h"

#include "Actors/LimenWeapon.h"
#include "Utils/LimenReplicationUtils.h"


ULimenProjectileFireMethod::ULimenProjectileFireMethod() : ProjectileMaxFreeFallTime(10.f), bAllowNonAuthorityPrediction(false)
{
}

void ULimenProjectileFireMethod::ProcessFire(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon, const uint64 ShotsToSimulate)
{
	if (!IsValid(Controller) || !IsValid(Pawn) || !IsValid(Weapon) || !GetWorld() || ShotsToSimulate == 0 ||
		!ProjectileClass || ProjectileClass->HasAnyClassFlags(CLASS_Abstract) ||
		!FMath::IsFinite(ProjectileMaxFreeFallTime) || ProjectileMaxFreeFallTime <= 0.f) { return; }
	Super::ProcessFire(Controller, Pawn, Weapon, ShotsToSimulate);
	
	if ((bAllowNonAuthorityPrediction && Limen::Replication::ShouldPerformNetworkPrediction(this)) ||
		GetNetworkProxyActor()->HasAuthority())
	{
		for (uint64 Shot = 0; Shot < ShotsToSimulate; ++Shot) { ProcessFireInternal(Controller, Pawn, Weapon); }
	}
}

/** Spawns a single projectile at the weapon's firing transform and schedules its expiry. */
void ULimenProjectileFireMethod::ProcessFireInternal(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon)
{
	FVector FiringLocation;
	FRotator FiringDirection;
	if (!Weapon->GetFiringLocationAndDirection(FiringLocation, FiringDirection)) { return; }
		
	AActor* Projectile = GetWorld()->SpawnActor<AActor>(ProjectileClass, FiringLocation, FiringDirection);
	if (!Projectile) { return; }
		
	ActiveProjectiles.Add(Projectile);
		
	ProjectileFreeFallTimer.Invalidate();
	GetWorld()->GetTimerManager().SetTimer(ProjectileFreeFallTimer,
		FTimerDelegate::CreateWeakLambda(this, [this, WeakProjectile = TWeakObjectPtr<AActor>(Projectile)]
		{
			RemoveProjectile(WeakProjectile);
		}), ProjectileMaxFreeFallTime, false);
}

void ULimenProjectileFireMethod::Deinitialize()
{
	if (GetWorld()) { GetWorld()->GetTimerManager().ClearAllTimersForObject(this); }
	for (const TWeakObjectPtr<AActor>& Projectile : ActiveProjectiles)
	{
		if (Projectile.IsValid()) { Projectile->Destroy(); }
	}
	ActiveProjectiles.Empty();
	Super::Deinitialize();
}

/** Destroys a still-valid projectile and removes its weak reference from tracking. */
void ULimenProjectileFireMethod::RemoveProjectile(const TWeakObjectPtr<AActor>& Projectile)
{
	if (!Projectile.IsValid()) { return; }
	
	ActiveProjectiles.Remove(Projectile.Get());
	Projectile->Destroy();
}
