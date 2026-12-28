// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Items/LimenItemBase.h"
#include "LimenWeapon.generated.h"


class ULimenProceduralRecoil;
class ADecalActor;
class ULimenWeaponFireMethod;
class ULimenDamageType;
class UCameraShakeBase;
class ULimenCameraComponent;
class USpringArmComponent;
class UCameraComponent;
class UAIPerceptionSystem;
class ULimenAttributeComponent;
class ULimenInventoryComponent;
class ALimenAmmo;
class ULimenWeaponDataAsset;
class ALimenWeapon;

USTRUCT(BlueprintType)
struct FAmmoData
{
	GENERATED_BODY()

	/** Number of rounds currently loaded in the weapon. */
	UPROPERTY(BlueprintReadOnly)
	int CurrentAmmo = 0; ///< Rounds currently loaded in the weapon.
	/** Number of compatible rounds available outside the magazine. */
	UPROPERTY(BlueprintReadOnly)
	int SpareAmmo = 0; ///< Compatible rounds available outside the magazine.
};

UENUM(BlueprintType)
enum class EInfiniteAmmoType : uint8
{
	Disabled			= 0u, ///< Consume ammunition normally.
	InfiniteBullets		= 1u, ///< Do not consume rounds from the current magazine.
	InfiniteMagazines	= 2u, ///< Allow magazines to be replenished without consuming spare ammunition.
};

/** Broadcast when a weapon's loaded ammunition changes. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAmmoUpdateDelegate, const int, CurrentAmmo);
/** Broadcast when a reload begins or is canceled, with the weapon and reload duration. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FWeaponReload, ALimenWeapon*, Weapon, const float, ReloadTime);
/** Broadcast when a weapon fires or its firing cooldown ends. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWeaponFireDelegate, ALimenWeapon*, Weapon);


/**
 * ALimenWeapon is a class representing a weapon in the LimenWeapons system.
 * It inherits from ALimenItemBase and adds functionality specific to weapons,
 * including firing, reloading, and handling ammo updates.
 * This class supports both single-shot and automatic firing modes.
 */
UCLASS(Blueprintable, BlueprintType)
class LIMENWEAPONS_API ALimenWeapon : public ALimenItemBase
{
	GENERATED_BODY()

public:
	/** Fired whenever loaded ammunition is updated. */
	UPROPERTY(BlueprintAssignable)
	FAmmoUpdateDelegate OnAmmoUpdated;
	UPROPERTY(BlueprintAssignable)
	FWeaponReload OnWeaponReload; ///< Fired when a reload starts.
	UPROPERTY(BlueprintAssignable)
	FWeaponReload OnWeaponReloadCanceled; ///< Fired when an active reload is canceled.
	UPROPERTY(BlueprintAssignable)
	FWeaponFireDelegate OnWeaponFired; ///< Fired for each weapon shot.
	UPROPERTY(BlueprintAssignable)
	FWeaponFireDelegate OnWeaponCooldownOver; ///< Fired when the fire-rate cooldown expires.
	
	/** Creates a weapon and initializes its default firing and ammunition state. */
	explicit ALimenWeapon(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
	/** Registers replicated weapon properties. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** Advances weapon firing and reload state. */
	virtual void Tick(float DeltaSeconds) override;
	/** Releases transient weapon resources before destruction. */
	virtual void BeginDestroy() override;
	/** Stops active weapon behavior when play ends. */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;
	
	/** Requests continuous trigger input and begins firing when permitted. */
	void HoldTrigger();
	/** Releases the trigger and stops automatic firing. */
	void StopHoldingTrigger();
	/** Requests a reload if the weapon can currently reload. */
	void StartReloading();
	/** Cancels the current reload, if any. */
	void StopReloading();

	UFUNCTION(BlueprintCallable)
	/** Returns whether the weapon is currently firing. */
	bool IsFiring() const;
	UFUNCTION(BlueprintCallable)
	/** Returns whether trigger input is being held. */
	bool IsHoldingTrigger() const;
	UFUNCTION(BlueprintCallable)
	/** Returns whether a reload is in progress. */
	bool IsReloading() const;
	UFUNCTION(BlueprintCallable)
	/** Returns whether a reload can start with the current ammunition and state. */
	virtual bool CanReload() const;
	UFUNCTION(BlueprintCallable)
	/** Returns whether current weapon state permits firing. */
	virtual bool CanFire() const;
	UFUNCTION(BlueprintCallable)
	/** Returns the class of ammunition accepted by this weapon. */
	TSubclassOf<ALimenAmmo> GetCompatibleAmmo() const;
	UFUNCTION(BlueprintCallable)
	/** Returns the number of loaded rounds. */
	int32 GetCurrentAmmo() const;
	UFUNCTION(BlueprintCallable)
	/** Returns the compatible spare ammunition needed to fill the magazine. */
	int32 GetAmmoCountUntilFull() const;

	UFUNCTION(BlueprintCallable)
	/** Returns the configured firing rate in rounds per minute. */
	float GetRoundsPerMinute() const;
	UFUNCTION(BlueprintCallable)
	/** Sets the configured firing rate in rounds per minute. */
	void SetRoundsPerMinute(const float NewValue);

	UFUNCTION(BlueprintCallable)
	/** Returns the configured reload duration in seconds. */
	float GetReloadTime() const;
	UFUNCTION(BlueprintCallable)
	/** Sets the reload duration in seconds. */
	void SetReloadTime(const float NewValue);

	UFUNCTION(BlueprintCallable)
	/** Returns the base damage assigned to each shot. */
	float GetBaseDamage() const;
	UFUNCTION(BlueprintCallable)
	/** Sets the base damage assigned to each shot. */
	void SetBaseDamage(const float NewValue);

	UFUNCTION(BlueprintCallable)
	/** Returns the maximum weapon range. */
	float GetWeaponRange() const;
	UFUNCTION(BlueprintCallable)
	/** Sets the maximum weapon range. */
	void SetWeaponRange(const float NewValue);

	UFUNCTION(BlueprintCallable)
	/** Returns the damage type class used by this weapon. */
	TSubclassOf<ULimenDamageType> GetDamageType() const;
	UFUNCTION(BlueprintCallable)
	/** Sets the damage type class used by this weapon. */
	void SetDamageType(const TSubclassOf<ULimenDamageType>& NewValue);

	UFUNCTION(BlueprintCallable)
	/** Returns the impact damage falloff multiplier. */
	float GetImpactDamageFalloffMultiplier() const;
	UFUNCTION(BlueprintCallable)
	/** Sets the impact damage falloff multiplier. */
	void SetImpactDamageFalloffMultiplier(const float NewValue);

	UFUNCTION(BlueprintCallable)
	/** Returns the distance damage falloff multiplier. */
	float GetDistanceDamageFalloffMultiplier() const;
	UFUNCTION(BlueprintCallable)
	/** Sets the distance damage falloff multiplier. */
	void SetDistanceDamageFalloffMultiplier(const float NewValue);

	UFUNCTION(BlueprintCallable)
	/** Returns the loudness used when reporting this weapon to AI perception. */
	float GetAINoiseEventLoudness() const;
	UFUNCTION(BlueprintCallable)
	/** Sets the loudness used when reporting this weapon to AI perception. */
	void SetAINoiseEventLoudness(const float NewValue);

	UFUNCTION(BlueprintCallable)
	/** Returns the range used for the weapon's firing sound. */
	float GetFireSoundRange() const;
	UFUNCTION(BlueprintCallable)
	/** Sets the range used for the weapon's firing sound. */
	void SetFireSoundRange(const float NewValue);

	UFUNCTION(BlueprintCallable)
	/** Returns the ammunition consumption policy. */
	EInfiniteAmmoType GetInfiniteAmmoType() const;
	UFUNCTION(BlueprintCallable)
	/** Sets the ammunition consumption policy. */
	void SetInfiniteAmmoType(const EInfiniteAmmoType NewValue);

	UFUNCTION(BlueprintCallable)
	/** Returns the origin and direction used for the next shot, if available. */
	virtual bool GetFiringLocationAndDirection(FVector& OutLocation, FRotator& OutDirection) const;
		
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters")
	TSoftClassPtr<ULimenWeaponFireMethod> FireMethodClass; ///< Fire behavior class loaded and instantiated for this weapon.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters")
	TSubclassOf<ULimenDamageType> DamageType; ///< Damage type applied by this weapon.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0"), Replicated)
	float BaseDamage; ///< Raw damage value assigned to a shot.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0"), Replicated)
	float RoundsPerMinute; ///< Maximum firing cadence in rounds per minute.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="1"), Replicated)
	int32 MagazineCapacity; ///< Maximum number of rounds held in the magazine.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0"), Replicated)
	float ReloadTimeInSeconds; ///< Duration of a magazine reload.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", Replicated)
	bool bIsAutomatic; ///< Whether holding the trigger repeats fire when ready.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters")
	TSubclassOf<ALimenAmmo> CompatibleAmmo; ///< Ammo item class accepted for replenishing this weapon.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0"))
	int32 InitialAmmo; ///< Number of compatible rounds initially assigned to the weapon.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0"), Replicated)
	float WeaponRange; ///< Maximum range at which shots are processed.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0", ClampMax="1"), Replicated)
	float ImpactDamageFalloffMultiplier; ///< Damage multiplier applied based on impact conditions.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0", ClampMax="1"), Replicated)
	float ImpactDistanceFalloffMultiplier; ///< Damage multiplier applied based on distance.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0"), Replicated)
	float FireSoundRange; ///< Radius used for the firing sound event.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", meta=(ClampMin="0"), Replicated)
	float AINoiseEventLoudness; ///< Loudness reported for AI noise events caused by firing.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters")
	TSubclassOf<UCameraShakeBase> RecoilCameraShakeClass; ///< Camera shake class played while firing.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", Replicated)
	bool bIsSilenced; ///< Whether firing should be treated as silenced.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters", Replicated)
	EInfiniteAmmoType InfiniteAmmoType; ///< Ammunition consumption policy for this weapon.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon Parameters")
	TSubclassOf<ULimenProceduralRecoil> RecoilClass; ///< Procedural recoil behavior instantiated for this weapon.
	
	/** Initializes weapon runtime state when play begins. */
	virtual void BeginPlay() override;
	/** Handles weapon behavior after it is dropped by its owner. */
	virtual void Dropped(AController* InController, APawn* InPawn) override;
	/** Handles weapon behavior after it is picked up by a pawn. */
	virtual void PickedUp(AController* InController, APawn* InPawn) override;

	/** Handles the start of a reload, including notifications. */
	virtual void ReloadStart();
	/** Handles cancellation of an active reload. */
	virtual void ReloadCancelled();
	/** Handles a shot after it has been fired. */
	virtual void WeaponFired();
	/** Handles a firing attempt when no ammunition is available. */
	virtual void WeaponFiredWithoutAmmo();
	/** Starts weapon firing effects and notifications. */
	virtual void StartWeaponFire();
	/** Stops weapon firing effects and notifications. */
	virtual void StopWeaponFire();

	/** Removes the specified number of rounds from the weapon. */
	virtual void DecrementAmmo(const int Value = 1);
	/** Performs one weapon firing attempt. */
	virtual void Fire();
	UFUNCTION()
	/** Completes a reload and transfers compatible ammunition into the magazine. */
	virtual void Reload();
	UFUNCTION()
	/** Updates dependent state after replicated ammunition changes. */
	virtual void OnRep_CurrentAmmo();
	
private:
#if WITH_DEV_AUTOMATION_TESTS
	friend struct FLimenWeaponTestAccess;
#endif
	/** Whether trigger input is currently held. */
	UPROPERTY(Replicated)
	bool bIsHoldingTrigger;
	/** Whether the weapon's firing-rate cooldown has elapsed. */
	UPROPERTY(Replicated)
	bool bIsFireRateCooldownOver;
	/** Whether a firing action is currently active. */
	UPROPERTY(Replicated)
	bool bIsFiring;
	/** Whether a reload operation is currently active. */
	UPROPERTY(Replicated)
	bool bIsReloading;
	/** Whether the weapon is ready to process its next shot. */
	UPROPERTY(Replicated)
	bool bIsNextShotReady;
	UPROPERTY(ReplicatedUsing=OnRep_CurrentAmmo, BlueprintReadOnly, meta=(AllowPrivateAccess=true))
	int32 CurrentAmmo; ///< Loaded rounds replicated to clients.

	FTimerHandle CooldownTimer; ///< Timer controlling the interval between consecutive shots.
	FTimerHandle ReloadTimer; ///< Timer controlling completion of the current reload.

	TWeakObjectPtr<UCameraShakeBase> RecoilCameraShakePtr; ///< Camera shake currently associated with firing.
	UPROPERTY(ReplicatedUsing=OnRep_FireMethodObject)
	TObjectPtr<ULimenWeaponFireMethod> FireMethodObject;
	UPROPERTY(Transient)
	TObjectPtr<ULimenProceduralRecoil> RecoilObject; ///< Local procedural recoil instance created from RecoilClass.
	bool bIsReplicatedPredictedShot; ///< Set while handling the server echo of an already predicted shot.

	int32 ShotsInARow; ///< Number of consecutive shots simulated in the current firing sequence.
	
	TWeakObjectPtr<AController> WeaponOwnerController; ///< Controller credited as the current weapon owner.
	UPROPERTY(Replicated)
	TObjectPtr<APawn> WeaponOwnerPawn;

	/** Handles expiry of the firing-rate cooldown timer. */
	void HandleWeaponCooldown();
	/** Marks the weapon ready to process another shot. */
	void SetNextShotReady();
	/** Starts the timer that completes the current reload. */
	void StartReloadTimer();
	/** Stops the active reload timer. */
	void StopReloadTimer();
	/** Performs the internal ammunition transfer for a reload. */
	void ReloadInternal();
	/** Returns whether an automatic weapon is blocked only by its firing-rate cooldown. */
	bool IsWaitingForFireRateCooldown() const;
	UFUNCTION()
	/** Initializes the fire method once it has replicated to a client. */
	void OnRep_FireMethodObject();
	
	/** Starts the camera recoil effect for firing. */
	virtual void StartFireCameraShake();
	/** Stops the camera recoil effect for firing. */
	virtual void StopFireCameraShake();

	UFUNCTION(Server, Reliable)
	/** Requests the server to update the weapon firing state. */
	void Server_SetFireState(const bool bEnabled);
	UFUNCTION(Server, Reliable)
	/** Requests the server to update the weapon reload state. */
	void Server_SetReloadState(const bool bEnabled);

	UFUNCTION(NetMulticast, Reliable)
	/** Notifies clients that reloading has started. */
	void Multicast_ReloadStart();
	UFUNCTION(NetMulticast, Reliable)
	/** Notifies clients that reloading has been canceled. */
	void Multicast_ReloadCanceled();

	UFUNCTION(NetMulticast, Unreliable)
	/** Starts firing effects on all clients. */
	void Multicast_StartWeaponFire();
	UFUNCTION(NetMulticast, Unreliable)
	/** Stops firing effects on all clients. */
	void Multicast_StopWeaponFire();
	UFUNCTION(NetMulticast, Unreliable)
	/** Notifies clients that a shot has been fired. */
	void Multicast_WeaponFired();

	/** Applies a local firing-state transition without issuing another server request. */
	void SetFireStateInternal(const bool bEnabled);
	/** Applies a local reload-state transition without issuing another server request. */
	void SetReloadStateInternal(const bool bEnabled);
};
