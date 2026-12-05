// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenAmmo.h"
#include "Actors/LimenWeapon.h"
#include "Components/LimenDamageComponent.h"
#include "FireMethods/LimenProjectileFireMethod.h"
#include "LimenWeaponTestTypes.generated.h"

UCLASS(Transient)
class ULimenWeaponDamageProbe : public UObject
{
	GENERATED_BODY()
public:
	TArray<FDamageInfo> Received;
	TWeakObjectPtr<ULimenDamageComponent> ReentrantComponent;
	bool bQueueOnReceive = false;
	mutable bool bQueueOnCalculate = false;
	mutable int32 CalculationCalls = 0;
	int32 FiredCount = 0;
	void QueueDamage() const
	{
		if (ULimenDamageComponent* Component = ReentrantComponent.Get())
		{
			for (int32 Index = 0; Index < 64; ++Index)
			{
				FDamageParameters Damage;
				Damage.DamageValue = 100.0f + Index;
				Component->ApplyDamage(nullptr, Component->GetOwner(), nullptr, MoveTemp(Damage));
			}
		}
	}
	float Calculate(const FDamageParameters& Params, const ULimenDamageType* Type) const
	{
		++CalculationCalls;
		if (bQueueOnCalculate) { bQueueOnCalculate = false; QueueDamage(); }
		return Params.DamageValue + 3.0f;
	}
	UFUNCTION()
	void Fired(ALimenWeapon* Weapon) { ++FiredCount; }
	UFUNCTION()
	void Damaged(AController* Instigator, AActor* Causer, TSubclassOf<ULimenDamageType> Type, const FDamageInfo& Damage)
	{
		Received.Add(Damage);
		if (bQueueOnReceive) { bQueueOnReceive = false; QueueDamage(); }
	}
};

UCLASS(Transient)
class ULimenWeaponDoubleDamage : public ULimenDamageType
{
	GENERATED_BODY()
public:
	virtual float ProcessRawDamage(float DeltaSeconds, const FDamageParameters& Params) override { return 2.0f * Params.DamageValue; }
};

UCLASS(Transient)
class ULimenWeaponPersistentDamage : public ULimenDamageType
{
	GENERATED_BODY()
public:
	int32 Ticks = 0;
	virtual float ProcessRawDamage(float DeltaSeconds, const FDamageParameters& Params) override { ++Ticks; return DeltaSeconds * Params.DamageValue; }
	virtual bool ShouldStopApplyingDamage() const override { return Ticks >= 3; }
};

UCLASS(Transient)
class ULimenWeaponTestFireMethod : public ULimenWeaponFireMethod
{
	GENERATED_BODY()
public:
	int32 Shots = 0;
	virtual void ProcessFire(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon, uint64 Count) override { Shots += Count; }
};

UCLASS(Transient)
class ALimenWeaponTestActor : public ALimenWeapon
{
	GENERATED_BODY()
public:
	ALimenWeaponTestActor() { FireMethodClass = ULimenWeaponTestFireMethod::StaticClass(); }
	void Configure(int32 Ammo, int32 Capacity, bool bAutomatic = false)
	{
		InitialAmmo = Ammo;
		MagazineCapacity = Capacity;
		RoundsPerMinute = 600.0f;
		ReloadTimeInSeconds = 0.1f;
		bIsAutomatic = bAutomatic;
	}
	void Shoot() { Fire(); }
	void Consume(int32 Count) { DecrementAmmo(Count); }
	void Refill() { Reload(); }
	void ConfigureAmmo(TSubclassOf<ALimenAmmo> Class) { CompatibleAmmo = Class; }
	bool bFiringViewValid = true;
	virtual bool GetFiringLocationAndDirection(FVector& Location, FRotator& Direction) const override
	{
		Location = GetActorLocation(); Direction = FRotator::ZeroRotator; return bFiringViewValid;
	}
protected:
	virtual void WeaponFired() override {}
};

UCLASS(Transient)
class ALimenWeaponTestProjectile : public AActor
{
	GENERATED_BODY()
};

UCLASS(Transient)
class ULimenWeaponTestProjectileMethod : public ULimenProjectileFireMethod
{
	GENERATED_BODY()
public:
	void ConfigureLifetime(float Lifetime) { ProjectileMaxFreeFallTime = Lifetime; }
};

UCLASS(Transient)
class ALimenWeaponTestAmmo : public ALimenAmmo
{
	GENERATED_BODY()
};

UCLASS(Transient)
class ALimenWeaponTestLineTraceActor : public ALimenWeaponTestActor
{
	GENERATED_BODY()
public:
	ALimenWeaponTestLineTraceActor() { FireMethodClass = ULimenLineTraceFireMethod::StaticClass(); }
protected:
	virtual void WeaponFired() override { ALimenWeapon::WeaponFired(); }
};