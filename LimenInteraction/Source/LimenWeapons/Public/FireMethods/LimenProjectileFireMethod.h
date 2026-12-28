// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LimenWeaponFireMethod.h"
#include "LimenProjectileFireMethod.generated.h"

/** Spawns projectile actors for simulated weapon shots and removes them after free fall. */
UCLASS()
class LIMENWEAPONS_API ULimenProjectileFireMethod : public ULimenWeaponFireMethod
{
	GENERATED_BODY()
	
public:
	/** Initializes projectile cleanup and prediction settings. */
	ULimenProjectileFireMethod();
	/** Stops projectile cleanup timers and removes any projectiles still tracked. */
	virtual void Deinitialize() override;
	
	/** Spawns the requested projectiles on the authority or when prediction is enabled. */
	virtual void ProcessFire(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon, const uint64 ShotsToSimulate) override;
	
	/** Sets the actor class spawned for each simulated shot. */
	FORCEINLINE void SetProjectileClass(const TSubclassOf<AActor>& NewProjectileClass) { ProjectileClass = NewProjectileClass; }
	/** Enables local projectile spawning during non-authority network prediction. */
	FORCEINLINE void AllowNonAuthorityPrediction(const bool bAllow) { bAllowNonAuthorityPrediction = bAllow; }
	
protected:
	UPROPERTY(EditDefaultsOnly, Category="Fire Method")
	TSubclassOf<AActor> ProjectileClass; ///< Actor class spawned at the weapon firing transform.
	/**
	 * @brief Time to check if the projectile is still valid and destroy it.
	 */
	UPROPERTY(EditDefaultsOnly, Category="Fire Method")
	float ProjectileMaxFreeFallTime; ///< Maximum lifetime before an unremoved projectile is destroyed.
	/**
	 * @brief If true, the projectile class should disable replication because the client will also spawn a local projectile,
	 * and that will spawn a duplicated projectile on the client.
	 * If false, the projectile class should enable replication.
	 */
	UPROPERTY(EditDefaultsOnly, Category="Fire Method")
	bool bAllowNonAuthorityPrediction; ///< Whether predicted clients may spawn local projectiles.
	
private:
	TSet<TWeakObjectPtr<AActor>> ActiveProjectiles; ///< Projectiles owned by this fire method until removal or cleanup.
	FTimerHandle ProjectileFreeFallTimer; ///< Timer that expires the latest spawned projectile.
	
	/** Spawns one projectile and schedules its maximum free-fall lifetime. */
	void ProcessFireInternal(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon);
	/** Removes a tracked projectile from the world and active set. */
	void RemoveProjectile(const TWeakObjectPtr<AActor>& Projectile);
};
