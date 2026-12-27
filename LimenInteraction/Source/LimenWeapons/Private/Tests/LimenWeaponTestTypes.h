// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenAmmo.h"
#include "Actors/LimenWeapon.h"
#include "Components/LimenDamageComponent.h"
#include "FireMethods/LimenProjectileFireMethod.h"
#include "LimenWeaponTestTypes.generated.h"

/** Probe object used to observe weapon damage calculations and damage events in tests. */
UCLASS(Transient)
class ULimenWeaponDamageProbe : public UObject
{
	GENERATED_BODY()
public:
	TArray<FDamageInfo> Received; ///< Damage notifications observed by the probe.
	TWeakObjectPtr<ULimenDamageComponent> ReentrantComponent; ///< Component used to queue additional damage during callbacks.
	bool bQueueOnReceive = false; ///< Whether the next received-damage callback queues more damage.
	mutable bool bQueueOnCalculate = false; ///< Whether the next calculation callback queues more damage.
	mutable int32 CalculationCalls = 0; ///< Number of damage calculation callbacks observed.
	int32 FiredCount = 0; ///< Number of weapon-fired notifications observed.
	/** Queues additional damage on the configured component. */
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
	/** Records a calculation and returns a test-adjusted raw damage value. */
	float Calculate(const FDamageParameters& Params, const ULimenDamageType* Type) const
	{
		++CalculationCalls;
		if (bQueueOnCalculate) { bQueueOnCalculate = false; QueueDamage(); }
		return Params.DamageValue + 3.0f;
	}
	UFUNCTION()
	/** Records a weapon-fired notification. */
	void Fired(ALimenWeapon* Weapon) { ++FiredCount; }
	UFUNCTION()
	/** Stores a received damage event and optionally tests reentrant queuing. */
	void Damaged(AController* Instigator, AActor* Causer, TSubclassOf<ULimenDamageType> Type, const FDamageInfo& Damage)
	{
		Received.Add(Damage);
		if (bQueueOnReceive) { bQueueOnReceive = false; QueueDamage(); }
	}
};

/** Test damage type that doubles each raw damage value. */
UCLASS(Transient)
class ULimenWeaponDoubleDamage : public ULimenDamageType
{
	GENERATED_BODY()
public:
	/** Returns twice the supplied raw damage. */
	virtual float ProcessRawDamage(float DeltaSeconds, const FDamageParameters& Params) override { return 2.0f * Params.DamageValue; }
};

/** Test damage type that applies damage over three ticks. */
UCLASS(Transient)
class ULimenWeaponPersistentDamage : public ULimenDamageType
{
	GENERATED_BODY()
public:
	int32 Ticks = 0; ///< Number of damage ticks processed.
	/** Applies damage proportional to elapsed time and increments the tick count. */
	virtual float ProcessRawDamage(float DeltaSeconds, const FDamageParameters& Params) override { ++Ticks; return DeltaSeconds * Params.DamageValue; }
	/** Stops applying damage after three ticks. */
	virtual bool ShouldStopApplyingDamage() const override { return Ticks >= 3; }
};

/** Fire method that records simulated shot counts for weapon tests. */
UCLASS(Transient)
class ULimenWeaponTestFireMethod : public ULimenWeaponFireMethod
{
	GENERATED_BODY()
public:
	int32 Shots = 0; ///< Total simulated shots received.
	/** Adds the requested shot count to the test total. */
	virtual void ProcessFire(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon, uint64 Count) override { Shots += Count; }
};

/** Weapon fixture exposing protected operations and configurable test state. */
UCLASS(Transient)
class ALimenWeaponTestActor : public ALimenWeapon
{
	GENERATED_BODY()
public:
	/** Configures the weapon to use the test fire method. */
	ALimenWeaponTestActor() { FireMethodClass = ULimenWeaponTestFireMethod::StaticClass(); }
	/** Sets ammunition, magazine, cadence, reload duration, and firing mode for a test. */
	void Configure(int32 Ammo, int32 Capacity, bool bAutomatic = false)
	{
		InitialAmmo = Ammo;
		MagazineCapacity = Capacity;
		RoundsPerMinute = 600.0f;
		ReloadTimeInSeconds = 0.1f;
		bIsAutomatic = bAutomatic;
	}
	/** Invokes the protected firing operation. */
	void Shoot() { Fire(); }
	/** Removes the requested ammunition count. */
	void Consume(int32 Count) { DecrementAmmo(Count); }
	/** Invokes the protected reload operation. */
	void Refill() { Reload(); }
	/** Sets the compatible ammunition class. */
	void ConfigureAmmo(TSubclassOf<ALimenAmmo> Class) { CompatibleAmmo = Class; }
	bool bFiringViewValid = true; ///< Controls the validity result of the test firing view.
	int32 StartFireCount = 0; ///< Number of start-firing notifications observed.
	int32 StopFireCount = 0; ///< Number of stop-firing notifications observed.
	/** Supplies a deterministic firing location and direction for tests. */
	virtual bool GetFiringLocationAndDirection(FVector& Location, FRotator& Direction) const override
	{
		Location = GetActorLocation(); Direction = FRotator::ZeroRotator; return bFiringViewValid;
	}
protected:
	/** Suppresses firing side effects in the basic test fixture. */
	virtual void WeaponFired() override {}
	/** Records a start-firing notification. */
	virtual void StartWeaponFire() override { ++StartFireCount; }
	/** Records a stop-firing notification. */
	virtual void StopWeaponFire() override { ++StopFireCount; }
};

/** Minimal projectile actor fixture. */
UCLASS(Transient)
class ALimenWeaponTestProjectile : public AActor
{
	GENERATED_BODY()
};

/** Projectile fire method fixture exposing its configured lifetime. */
UCLASS(Transient)
class ULimenWeaponTestProjectileMethod : public ULimenProjectileFireMethod
{
	GENERATED_BODY()
public:
	/** Sets the fixture projectile lifetime. */
	void ConfigureLifetime(float Lifetime) { ProjectileMaxFreeFallTime = Lifetime; }
};

/** Minimal ammunition actor fixture. */
UCLASS(Transient)
class ALimenWeaponTestAmmo : public ALimenAmmo
{
	GENERATED_BODY()
};

/** Weapon fixture that exercises the line-trace fire method. */
UCLASS(Transient)
class ALimenWeaponTestLineTraceActor : public ALimenWeaponTestActor
{
	GENERATED_BODY()
public:
	/** Configures the fixture to use the line-trace fire method. */
	ALimenWeaponTestLineTraceActor() { FireMethodClass = ULimenLineTraceFireMethod::StaticClass(); }
protected:
	/** Runs the base weapon-fired behavior for line-trace tests. */
	virtual void WeaponFired() override { ALimenWeapon::WeaponFired(); }
};