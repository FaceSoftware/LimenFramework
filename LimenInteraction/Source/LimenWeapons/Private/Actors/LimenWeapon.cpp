// Copyright Face Software. All Rights Reserved.


#include "Actors/LimenWeapon.h"

#include "DamageTypes/LimenDamageType.h"
#include "AISystem.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "Actors/LimenAmmo.h"
#include "Camera/CameraShakeBase.h"
#include "Components/LimenInventoryComponent.h"
#include "Components/PrimitiveComponent.h"
#include "FireMethods/LimenWeaponFireMethod.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "Perception/AIPerceptionSystem.h"
#include "Perception/AISense_Hearing.h"
#include "Recoil/LimenProceduralRecoil.h"
#include "Utils/LimenReplicationUtils.h"


ALimenWeapon::ALimenWeapon(const FObjectInitializer& InObjectInitializer) : Super(InObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bReplicateUsingRegisteredSubObjectList = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(20.f);
	SetMinNetUpdateFrequency(5.f);

	FireMethodClass = ULimenWeaponFireMethod::StaticClass();
	DamageType = ULimenDamageType::StaticClass();
	BaseDamage = 0.f;
	RoundsPerMinute = 0.f;
	MagazineCapacity = 0;
	InitialAmmo = 0;
	bIsSilenced = false;
	InfiniteAmmoType = EInfiniteAmmoType::Disabled;

	bIsHoldingTrigger = false;
	bIsFireRateCooldownOver = true;
	bIsReloading = false;
	bIsAutomatic = false;
	bIsNextShotReady = true;
	bIsFiring = false;
	ReloadTimeInSeconds = 0;
	WeaponRange = 0;
	ImpactDamageFalloffMultiplier = 0;
	ImpactDistanceFalloffMultiplier = 1;
	FireSoundRange = 5000;
	AINoiseEventLoudness = 0;
	CurrentAmmo = 0;
	ShotsInARow = 0;
	bIsReplicatedPredictedShot = false;
}

void ALimenWeapon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	constexpr FDoRepLifetimeParams Params(COND_None, REPNOTIFY_OnChanged, true);

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, BaseDamage, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, RoundsPerMinute, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, MagazineCapacity, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ReloadTimeInSeconds, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bIsAutomatic, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, WeaponRange, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ImpactDamageFalloffMultiplier, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ImpactDistanceFalloffMultiplier, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, FireSoundRange, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, AINoiseEventLoudness, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bIsSilenced, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, InfiniteAmmoType, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, CurrentAmmo, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bIsHoldingTrigger, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bIsFireRateCooldownOver, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bIsFiring, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bIsReloading, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bIsNextShotReady, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, FireMethodObject, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, WeaponOwnerPawn, Params)
}

void ALimenWeapon::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bIsHoldingTrigger)
	{
		Fire();
	}
	else
	{
		ShotsInARow = 0;
	}

	if (RecoilObject && WeaponOwnerPawn && WeaponOwnerPawn->IsLocallyControlled())
	{
		RecoilObject->UpdateRecoil(WeaponOwnerPawn->GetController(), DeltaSeconds);
	}
}

void ALimenWeapon::BeginDestroy()
{
	Super::BeginDestroy();
	
	if (FireMethodObject)
	{
		FireMethodObject->Deinitialize();
	}
}

void ALimenWeapon::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	if (GetWorld()) { GetWorld()->GetTimerManager().ClearAllTimersForObject(this); }
	if (FireMethodObject)
	{
		FireMethodObject->Deinitialize();
		RemoveReplicatedSubObject(FireMethodObject);
		FireMethodObject = nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, FireMethodObject, this)
	}
	RecoilObject = nullptr;
	bIsHoldingTrigger = false;
	bIsReloading = false;
	bIsFiring = false;
	WeaponOwnerController.Reset();
	WeaponOwnerPawn = nullptr;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, WeaponOwnerPawn, this)
	Super::EndPlay(EndPlayReason);
}

void ALimenWeapon::HoldTrigger()
{
	NETWORK_PREDICTION(SetFireStateInternal(true), Server_SetFireState(true))
}

void ALimenWeapon::StopHoldingTrigger()
{
	NETWORK_PREDICTION(SetFireStateInternal(false), Server_SetFireState(false))
}

void ALimenWeapon::StartReloading()
{
	NETWORK_PREDICTION(SetReloadStateInternal(true), Server_SetReloadState(true))
}

void ALimenWeapon::StopReloading()
{
	NETWORK_PREDICTION(SetReloadStateInternal(false), Server_SetReloadState(false))
}

bool ALimenWeapon::IsFiring() const
{
	return bIsFiring;
}

bool ALimenWeapon::IsHoldingTrigger() const
{
	return bIsHoldingTrigger;
}

float ALimenWeapon::GetReloadTime() const
{
	return ReloadTimeInSeconds;
}

void ALimenWeapon::SetReloadTime(const float NewValue)
{
	ReloadTimeInSeconds = NewValue;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ReloadTimeInSeconds, this)
}

bool ALimenWeapon::IsReloading() const
{
	return bIsReloading;
}

bool ALimenWeapon::CanReload() const
{
	if (bIsReloading || MagazineCapacity <= 0 || CurrentAmmo >= MagazineCapacity) { return false; }
	if (InfiniteAmmoType != EInfiniteAmmoType::Disabled) { return true; }
	const ULimenInventoryComponent* Inventory = WeaponOwnerPawn ? WeaponOwnerPawn->FindComponentByClass<ULimenInventoryComponent>() : nullptr;
	return Inventory && CompatibleAmmo && Inventory->PeekItems(CompatibleAmmo).Num() > 0;
}

bool ALimenWeapon::CanFire() const
{
	if (!FireMethodObject || !WeaponOwnerController.IsValid() || !IsValid(WeaponOwnerPawn) ||
		!FMath::IsFinite(RoundsPerMinute) || RoundsPerMinute <= 0.f) { return false; }
	if (bIsReloading)
	{
		return false;
	}

	if (!bIsAutomatic && ShotsInARow > 0)
	{
		return false;
	}

	if (!bIsFireRateCooldownOver)
	{
		return false;
	}

	switch (InfiniteAmmoType)
	{
	case EInfiniteAmmoType::InfiniteBullets:
		return true;

	default:
		break;
	}

	return CurrentAmmo > 0;
}

float ALimenWeapon::GetBaseDamage() const
{
	return BaseDamage;
}

void ALimenWeapon::SetBaseDamage(const float NewValue)
{
	BaseDamage = NewValue;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, BaseDamage, this)
}

float ALimenWeapon::GetWeaponRange() const
{
	return WeaponRange;
}

void ALimenWeapon::SetWeaponRange(const float NewValue)
{
	WeaponRange = NewValue;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, WeaponRange, this)
}

TSubclassOf<ULimenDamageType> ALimenWeapon::GetDamageType() const
{
	return DamageType;
}

void ALimenWeapon::SetDamageType(const TSubclassOf<ULimenDamageType>& NewValue)
{
	DamageType = NewValue;
}

float ALimenWeapon::GetImpactDamageFalloffMultiplier() const
{
	return ImpactDamageFalloffMultiplier;
}

void ALimenWeapon::SetImpactDamageFalloffMultiplier(const float NewValue)
{
	ImpactDamageFalloffMultiplier = NewValue;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ImpactDamageFalloffMultiplier, this)
}

float ALimenWeapon::GetDistanceDamageFalloffMultiplier() const
{
	return ImpactDistanceFalloffMultiplier;
}

void ALimenWeapon::SetDistanceDamageFalloffMultiplier(const float NewValue)
{
	ImpactDistanceFalloffMultiplier = NewValue;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ImpactDistanceFalloffMultiplier, this)
}

float ALimenWeapon::GetAINoiseEventLoudness() const
{
	return AINoiseEventLoudness;
}

void ALimenWeapon::SetAINoiseEventLoudness(const float NewValue)
{
	AINoiseEventLoudness = NewValue;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, AINoiseEventLoudness, this)
}

float ALimenWeapon::GetFireSoundRange() const
{
	return FireSoundRange;
}

void ALimenWeapon::SetFireSoundRange(const float NewValue)
{
	FireSoundRange = NewValue;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, FireSoundRange, this)
}

EInfiniteAmmoType ALimenWeapon::GetInfiniteAmmoType() const
{
	return InfiniteAmmoType;
}

void ALimenWeapon::SetInfiniteAmmoType(const EInfiniteAmmoType NewValue)
{
	InfiniteAmmoType = NewValue;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, InfiniteAmmoType, this)
}

bool ALimenWeapon::GetFiringLocationAndDirection(FVector& OutLocation, FRotator& OutDirection) const
{
	if (UNLIKELY(!WeaponOwnerPawn)) { return false; }

	FVector Location;
	FRotator Rotation;
	WeaponOwnerPawn->GetActorEyesViewPoint(Location, Rotation);

	OutLocation = Location;
	OutDirection = Rotation;
	
	return true;
}

TSubclassOf<ALimenAmmo> ALimenWeapon::GetCompatibleAmmo() const
{
	return CompatibleAmmo;
}

int32 ALimenWeapon::GetCurrentAmmo() const
{
	return CurrentAmmo;
}

int32 ALimenWeapon::GetAmmoCountUntilFull() const
{
	check(MagazineCapacity >= CurrentAmmo);
	return MagazineCapacity - CurrentAmmo;
}

float ALimenWeapon::GetRoundsPerMinute() const
{
	return RoundsPerMinute;
}

void ALimenWeapon::SetRoundsPerMinute(const float NewValue)
{
	if (FMath::IsFinite(NewValue) && RoundsPerMinute != NewValue)
	{
		RoundsPerMinute = FMath::Max(0.f, NewValue);
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, RoundsPerMinute, this)
	}
}

void ALimenWeapon::BeginPlay()
{
	Super::BeginPlay();
	
	MagazineCapacity = FMath::Max(0, MagazineCapacity);

	if (HasAuthority())
	{
		CurrentAmmo = FMath::Clamp(InitialAmmo, 0, MagazineCapacity);
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, CurrentAmmo, this)

		if (UClass* Class = FireMethodClass.LoadSynchronous(); Class && !Class->HasAnyClassFlags(CLASS_Abstract))
		{
			FireMethodObject = NewObject<ULimenWeaponFireMethod>(this, Class);
			FireMethodObject->Initialize();
			AddReplicatedSubObject(FireMethodObject);
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, FireMethodObject, this)
		}
	}

	if (UClass* Class = RecoilClass.Get(); Class && !Class->HasAnyClassFlags(CLASS_Abstract))
	{
		RecoilObject = NewObject<ULimenProceduralRecoil>(this, Class);
	}
	
	if (GetWorld()->IsGameWorld())
	{
		ensureAlways(!FMath::IsNegativeOrNegativeZero(RoundsPerMinute));
	}
}

void ALimenWeapon::Dropped(AController* InController, APawn* InPawn)
{
	Super::Dropped(InController, InPawn);

	TArray<UPrimitiveComponent*> Components;
	GetComponents<UPrimitiveComponent>(Components);	
	for (UPrimitiveComponent*& Component : Components)
	{
		Component->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Component->SetSimulatePhysics(true);
	}
	
	WeaponOwnerController.Reset();
	WeaponOwnerPawn = nullptr;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, WeaponOwnerPawn, this)
	if (RecoilObject) { RecoilObject->ResetRecoil(); }
	SetFireStateInternal(false);
	StopReloadTimer();
}

void ALimenWeapon::PickedUp(AController* InController, APawn* InPawn)
{
	Super::PickedUp(InController, InPawn);
	
	WeaponOwnerController = InController;
	WeaponOwnerPawn = InPawn;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, WeaponOwnerPawn, this)

	TArray<UPrimitiveComponent*> Components;
	GetComponents<UPrimitiveComponent>(Components);
	for (UPrimitiveComponent* Component : Components)
	{
		Component->SetSimulatePhysics(false);
		Component->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
}

void ALimenWeapon::DecrementAmmo(const int Value)
{
	if (Value <= 0) { return; }
	switch (InfiniteAmmoType)
	{
	case EInfiniteAmmoType::InfiniteMagazines:
	case EInfiniteAmmoType::Disabled:
		{
			CurrentAmmo = FMath::Max(0, CurrentAmmo - Value);
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, CurrentAmmo, this)
			OnAmmoUpdated.Broadcast(CurrentAmmo);
		}
		break;
		
	case EInfiniteAmmoType::InfiniteBullets:
		{
		}
		break;

	default:
		{
		}
		break;
	}
}

void ALimenWeapon::ReloadStart()
{
	OnWeaponReload.Broadcast(this, GetReloadTime());
}

void ALimenWeapon::ReloadCancelled()
{
	OnWeaponReloadCanceled.Broadcast(this, ReloadTimeInSeconds);
}

void ALimenWeapon::WeaponFired()
{
	StartFireCameraShake();
	StopFireCameraShake();

	if (RecoilObject && !bIsReplicatedPredictedShot && WeaponOwnerPawn && WeaponOwnerPawn->IsLocallyControlled())
	{
		RecoilObject->ProcessRecoil(WeaponOwnerPawn->GetController(), WeaponOwnerPawn, this);
	}

	if (HasAuthority() && !bIsSilenced)
	{
		UAISystem* AISystem = GetWorld() ? Cast<UAISystem>(GetWorld()->GetAISystem()) : nullptr;
		if (UAIPerceptionSystem* AIPerceptionSystem = AISystem ? AISystem->GetPerceptionSystem() : nullptr)
		{
			const FAINoiseEvent NoiseEvent(this, GetActorLocation(), GetAINoiseEventLoudness(),
										   GetFireSoundRange());

			AIPerceptionSystem->OnEvent(NoiseEvent);
		}
	}

	OnWeaponFired.Broadcast(this);
}

void ALimenWeapon::WeaponFiredWithoutAmmo()
{
}

void ALimenWeapon::StartWeaponFire()
{
}

void ALimenWeapon::StopWeaponFire()
{
}

void ALimenWeapon::Fire()
{
	if (!CanFire())
	{
		// An automatic weapon waiting for its next shot is still firing.
		if (IsWaitingForFireRateCooldown()) { return; }

		if (bIsFiring)
		{
			bIsFiring = false;
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bIsFiring, this)
			
			if (HasAuthority())
			{
				Multicast_StopWeaponFire();
			}
			else
			{
				StopWeaponFire();
			}
		}

		if (CurrentAmmo <= 0)
		{
			WeaponFiredWithoutAmmo();
		}
	}
	else
	{
		if (!bIsFiring)
		{
			bIsFiring = true;
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bIsFiring, this)

			if (HasAuthority())
			{
				Multicast_StartWeaponFire();
			}
			else
			{
				StartWeaponFire();
			}
		}
		DecrementAmmo();
			
		check(FireMethodObject)
		FireMethodObject->ProcessFire(WeaponOwnerController.Get(), WeaponOwnerPawn.Get(), this, 1.f);
		++ShotsInARow;

		if (HasAuthority())
		{
			Multicast_WeaponFired();
		}
		else
		{
			WeaponFired();
		}

		bIsFireRateCooldownOver = false;
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bIsFireRateCooldownOver, this)
		
		if (const float SecondsPerRound = 1.f / (RoundsPerMinute / 60.f); !FMath::IsNearlyZero(SecondsPerRound))
		{
			if (!GetWorld()->GetTimerManager().IsTimerActive(CooldownTimer))
			{
				GetWorld()->GetTimerManager().SetTimer(CooldownTimer, this, &ThisClass::HandleWeaponCooldown, SecondsPerRound, false);
			}
		}
		else
		{
			HandleWeaponCooldown();
		}
	}
}

bool ALimenWeapon::IsWaitingForFireRateCooldown() const
{
	const bool bHasAmmo = InfiniteAmmoType == EInfiniteAmmoType::InfiniteBullets || CurrentAmmo > 0;
	return bIsAutomatic && !bIsFireRateCooldownOver && !bIsReloading && bHasAmmo &&
		FireMethodObject && WeaponOwnerController.IsValid() && IsValid(WeaponOwnerPawn) &&
		FMath::IsFinite(RoundsPerMinute) && RoundsPerMinute > 0.f;
}

void ALimenWeapon::Reload()
{
	switch (InfiniteAmmoType)
	{
	case EInfiniteAmmoType::InfiniteBullets:
	case EInfiniteAmmoType::InfiniteMagazines:
		{
			CurrentAmmo = MagazineCapacity;
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, CurrentAmmo, this)
		}
		break;

	default:
		{
			ULimenInventoryComponent* Inventory = WeaponOwnerPawn ? WeaponOwnerPawn->FindComponentByClass<ULimenInventoryComponent>() : nullptr;
			if (Inventory && CompatibleAmmo)
			{
				const auto Ammo = Inventory->GetItems(CompatibleAmmo, FMath::Max(0, MagazineCapacity - CurrentAmmo));
				CurrentAmmo += Ammo.Num();
				for (const auto& Item : Ammo) { if (AActor* Actor = Item->GetActor()) { Actor->Destroy(); } }
				MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, CurrentAmmo, this)
			}
		}
		break;
	}
	OnAmmoUpdated.Broadcast(CurrentAmmo);
}

void ALimenWeapon::OnRep_CurrentAmmo()
{
	OnAmmoUpdated.Broadcast(CurrentAmmo);
}

void ALimenWeapon::OnRep_FireMethodObject()
{
	if (FireMethodObject)
	{
		FireMethodObject->Initialize();
	}
}

void ALimenWeapon::HandleWeaponCooldown()
{
	bIsFireRateCooldownOver = true;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bIsFireRateCooldownOver, this)
	OnWeaponCooldownOver.Broadcast(this);
}

void ALimenWeapon::SetNextShotReady()
{
	bIsNextShotReady = true;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bIsNextShotReady, this)
}

void ALimenWeapon::StartReloadTimer()
{
	bIsReloading = true;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bIsReloading, this)
	GetWorld()->GetTimerManager().SetTimer(ReloadTimer, this, &ThisClass::ReloadInternal, ReloadTimeInSeconds, false);
	if (!FMath::IsFinite(ReloadTimeInSeconds) || ReloadTimeInSeconds <= 0.f) { ReloadInternal(); }
}

void ALimenWeapon::StopReloadTimer()
{
	bIsReloading = false;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bIsReloading, this)
	GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
}

void ALimenWeapon::ReloadInternal()
{
	Reload();
	StopReloadTimer();
}

void ALimenWeapon::StartFireCameraShake()
{
	if (!RecoilCameraShakeClass) { return; }

	const APawn* Pawn = GetOwner<APawn>();
	if (!Pawn) { return; }

	const APlayerController* PC = Pawn->GetController<APlayerController>();
	if (!PC) { return; }

	if (RecoilCameraShakePtr.IsValid() && RecoilCameraShakePtr->IsActive())
	{
		PC->PlayerCameraManager->StopCameraShake(RecoilCameraShakePtr.Get(), false);
		RecoilCameraShakePtr.Reset();
	}
	
	RecoilCameraShakePtr = PC->PlayerCameraManager->StartCameraShake(RecoilCameraShakeClass);
}

void ALimenWeapon::StopFireCameraShake()
{
	if (!RecoilCameraShakePtr.IsValid()) { return; }

	if (const APawn* Pawn = GetOwner<APawn>(); Pawn && Pawn->IsPlayerControlled() && Pawn->IsLocallyControlled())
	{
		if (const APlayerController* PC = Pawn->GetController<APlayerController>();
			PC && RecoilCameraShakePtr->IsActive())
		{
			PC->PlayerCameraManager->StopCameraShake(RecoilCameraShakePtr.Get(), false);
		}
	}
}

void ALimenWeapon::Server_SetFireState_Implementation(const bool bEnabled)
{
	SetFireStateInternal(bEnabled);
}

void ALimenWeapon::Server_SetReloadState_Implementation(const bool bEnabled)
{
	SetReloadStateInternal(bEnabled);
}

void ALimenWeapon::Multicast_ReloadCanceled_Implementation()
{
	if (const auto* OwnerPawn = GetOwner<APawn>(); !HasAuthority() && OwnerPawn && OwnerPawn->IsLocallyControlled())
	{
		return;
	}

	ReloadCancelled();
}

void ALimenWeapon::Multicast_ReloadStart_Implementation()
{
	if (const auto* OwnerPawn = GetOwner<APawn>(); !HasAuthority() && OwnerPawn && OwnerPawn->IsLocallyControlled())
	{
		return;
	}

	ReloadStart();
}

void ALimenWeapon::Multicast_StartWeaponFire_Implementation()
{
	StartWeaponFire();
}

void ALimenWeapon::Multicast_StopWeaponFire_Implementation()
{
	StopWeaponFire();
}

void ALimenWeapon::Multicast_WeaponFired_Implementation()
{
	// A predicting client already applied recoil for this shot in Fire().
	const TGuardValue<bool> Guard(bIsReplicatedPredictedShot, !HasAuthority() && WeaponOwnerController.IsValid());
	WeaponFired();
}

void ALimenWeapon::SetFireStateInternal(const bool bEnabled)
{
	if (bEnabled != bIsHoldingTrigger)
	{
		if (!bEnabled)
		{
			ShotsInARow = 0;
			if (bIsFiring) { Multicast_StopWeaponFire(); }
		}
		bIsHoldingTrigger = bEnabled;
		bIsFiring = false;
		
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bIsHoldingTrigger, this)
		MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, bIsFiring, this)
	}
}

void ALimenWeapon::SetReloadStateInternal(const bool bEnabled)
{
	if (bEnabled)
	{
		if (!CanReload())
		{
			return;
		}

		StartReloadTimer();
		if (HasAuthority())
		{
			Multicast_ReloadStart();
		}
		else
		{
			ReloadStart();
		}
	}
	else
	{
		if (bIsReloading)
		{
			StopReloadTimer();
			if (HasAuthority())
			{
				Multicast_ReloadCanceled();
			}
			else
			{
				ReloadCancelled();
			}
		}
	}
}
