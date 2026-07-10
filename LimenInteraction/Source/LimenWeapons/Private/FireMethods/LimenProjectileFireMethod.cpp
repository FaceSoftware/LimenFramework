// Fill out your copyright notice in the Description page of Project Settings.


#include "FireMethods/LimenProjectileFireMethod.h"

#include "Actors/LimenWeapon.h"
#include "Utils/LimenReplicationUtils.h"


ULimenProjectileFireMethod::ULimenProjectileFireMethod() : ProjectileMaxFreeFallTime(10.f), bAllowNonAuthorityPrediction(false)
{
}

void ULimenProjectileFireMethod::ProcessFire(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon, const uint64 ShotsToSimulate)
{
	Super::ProcessFire(Controller, Pawn, Weapon, ShotsToSimulate);
	
	if ((bAllowNonAuthorityPrediction && FLimenReplicationUtils::ShouldPerformNetworkPrediction(this)) ||
		GetNetworkProxyActor()->HasAuthority())
	{
		ProcessFireInternal(Controller, Pawn, Weapon);
	}
}

void ULimenProjectileFireMethod::ProcessFireInternal(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon)
{
	FVector FiringLocation;
	FRotator FiringDirection;
	Weapon->GetFiringLocationAndDirection(FiringLocation, FiringDirection);
		
	AActor* Projectile = GetWorld()->SpawnActor<AActor>(ProjectileClass, FiringLocation, FiringDirection);
	check(Projectile)
		
	ActiveProjectiles.Add(Projectile);
		
	GetWorld()->GetTimerManager().SetTimer(ProjectileFreeFallTimer,
		[WeakThis = TWeakObjectPtr(this), WeakProjectile = TWeakObjectPtr(Projectile)]
	{
		if (!WeakThis.IsValid()) { return; }
		WeakThis->RemoveProjectile(WeakProjectile);
	}
	, ProjectileMaxFreeFallTime, false);
}

void ULimenProjectileFireMethod::RemoveProjectile(const TWeakObjectPtr<AActor>& Projectile)
{
	if (!Projectile.IsValid()) { return; }
	
	ActiveProjectiles.Remove(Projectile.Get());
	Projectile->Destroy();
}
