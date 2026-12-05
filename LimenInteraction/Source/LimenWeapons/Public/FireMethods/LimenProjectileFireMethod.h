// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LimenWeaponFireMethod.h"
#include "LimenProjectileFireMethod.generated.h"

/**
 * 
 */
UCLASS()
class LIMENWEAPONS_API ULimenProjectileFireMethod : public ULimenWeaponFireMethod
{
	GENERATED_BODY()
	
public:
	ULimenProjectileFireMethod();
	virtual void Deinitialize() override;
	
	virtual void ProcessFire(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon, const uint64 ShotsToSimulate) override;
	
	FORCEINLINE void SetProjectileClass(const TSubclassOf<AActor>& NewProjectileClass) { ProjectileClass = NewProjectileClass; }
	FORCEINLINE void AllowNonAuthorityPrediction(const bool bAllow) { bAllowNonAuthorityPrediction = bAllow; }
	
protected:
	UPROPERTY(EditDefaultsOnly, Category="Fire Method")
	TSubclassOf<AActor> ProjectileClass;
	/**
	 * @brief Time to check if the projectile is still valid and destroy it.
	 */
	UPROPERTY(EditDefaultsOnly, Category="Fire Method")
	float ProjectileMaxFreeFallTime;
	/**
	 * @brief If true, the projectile class should disable replication because the client will also spawn a local projectile,
	 * and that will spawn a duplicated projectile on the client.
	 * If false, the projectile class should enable replication.
	 */
	UPROPERTY(EditDefaultsOnly, Category="Fire Method")
	bool bAllowNonAuthorityPrediction;
	
private:
	TSet<TWeakObjectPtr<AActor>> ActiveProjectiles;
	FTimerHandle ProjectileFreeFallTimer;
	
	void ProcessFireInternal(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon);
	void RemoveProjectile(const TWeakObjectPtr<AActor>& Projectile);
};
