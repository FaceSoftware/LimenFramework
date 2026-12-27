// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Tickable.h"
#include "UObject/LimenReplicatedUObject.h"
#include "UObject/Object.h"
#include "LimenWeaponFireMethod.generated.h"

class APawn;
class AController;
struct FVector_NetQuantize100;
class UNiagaraComponent;
class UNiagaraSystem;
class UMaterialInterface;
enum ECollisionChannel : int;
class ALimenWeapon;


/**
 * Blueprintable and network-aware base class for weapon fire methods in the LimenWeapons system.
 * This class provides a blueprint for implementing various weapon firing behaviors and supports
 * customization and extension for specific use cases.
 */
UCLASS(Blueprintable, BlueprintType)
class LIMENWEAPONS_API ULimenWeaponFireMethod : public ULimenReplicatedUObject
{
	GENERATED_BODY()

public:
	/** Prepares this fire method for use by its owning weapon. */
	virtual void Initialize();
	/** Releases resources created during initialization. */
	virtual void Deinitialize();
	
	/** Performs the requested number of shots for the supplied weapon and owner. */
	virtual void ProcessFire(AController* InController, APawn* InPawn, ALimenWeapon* InWeapon, uint64 InShotsToSimulate);
};


UCLASS()
class LIMENWEAPONS_API ULimenLineTraceFireMethod : public ULimenWeaponFireMethod, public FTickableGameObject
{
	GENERATED_BODY()

public:
	/** Creates a line-trace fire method with default trace and effect settings. */
	ULimenLineTraceFireMethod();
	/** Initializes trace-related resources and runtime state. */
	virtual void Initialize() override;
	/** Releases active tracer resources and runtime state. */
	virtual void Deinitialize() override;

	/** Simulates the requested shots using collision traces and impact effects. */
	virtual void ProcessFire(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon, const uint64 ShotsToSimulate) override;

#pragma region FTickableGameObject

	/** Advances active bullet tracers and removes expired effects. */
	virtual void Tick(float DeltaTime) override;
	/** Returns the tickability policy for this fire method. */
	virtual ETickableTickType GetTickableTickType() const override;
	/** Indicates whether active effects require ticking. */
	virtual bool IsTickable() const override;
	/** Returns the stat identifier used to profile ticking. */
	virtual TStatId GetStatId() const override;
	/** Indicates whether this fire method ticks while the game is paused. */
	virtual bool IsTickableWhenPaused() const override;
	/** Indicates whether this fire method ticks in the editor. */
	virtual bool IsTickableInEditor() const override;
	/** Returns the world associated with this fire method. */
	virtual UWorld* GetTickableGameObjectWorld() const override;

#pragma endregion

protected:
	UPROPERTY(EditDefaultsOnly, Category="Debug")
	bool bDebugMode; ///< Enables debug visualization of weapon traces.
	
	UPROPERTY(EditDefaultsOnly, Category="Collision")
	TEnumAsByte<ECollisionChannel> TraceChannel; ///< Collision channel used for line traces.

	UPROPERTY(EditDefaultsOnly, Category="VFX")
	TObjectPtr<UMaterialInterface> BulletHoleDecalMaterial; ///< Material applied to impact decals.
	UPROPERTY(EditDefaultsOnly, Category="VFX")
	TObjectPtr<UNiagaraSystem> BulletTracer; ///< Niagara system used to render bullet tracers.
	UPROPERTY(EditDefaultsOnly, Category="VFX")
	float BulletTracerSpeed; ///< World-space speed used to advance tracer effects.
	UPROPERTY(EditDefaultsOnly, Category="VFX")
	float TracerLifetimeSeconds; ///< Duration before a tracer effect expires.
	UPROPERTY(EditDefaultsOnly, Category="VFX")
	FVector DecalSize; ///< Dimensions of spawned impact decals.
	UPROPERTY(EditDefaultsOnly, Category="VFX", meta=(Units=seconds))
	float DecalLifetime; ///< Duration before spawned impact decals are removed.

private:
	struct FTracerData
	{
		UNiagaraComponent* Tracer = nullptr; ///< Niagara component displaying this tracer.
		float Lifetime = 0.f; ///< Remaining lifetime before the tracer is removed.
		FVector Direction = FVector::ZeroVector; ///< World-space direction of tracer movement.
		float RemainingDistance = 0.f; ///< Distance left to travel before the tracer reaches its end point.
	};
	
	TArray<FTracerData> Tracers; ///< Bullet tracers currently being advanced.
	
	UFUNCTION(NetMulticast, Unreliable)
	/** Spawns a bullet tracer effect on all clients. */
	void Multicast_SpawnBulletTracer(const ALimenWeapon* Weapon, const FVector& End);
	UFUNCTION(NetMulticast, Unreliable)
	/** Spawns an impact decal effect on all clients. */
	void Multicast_SpawnBulletDecal(const FVector& Location, const FRotator& Orientation);
};
