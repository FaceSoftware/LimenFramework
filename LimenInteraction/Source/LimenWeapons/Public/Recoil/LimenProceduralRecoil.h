// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/LimenReplicatedUObject.h"
#include "LimenProceduralRecoil.generated.h"


class ALimenWeapon;

/** Generates randomized weapon recoil and replicates the seed for consistent results. */
UCLASS()
class LIMENWEAPONS_API ULimenProceduralRecoil : public ULimenReplicatedUObject
{
	GENERATED_BODY()
	
public:
	/** Initializes recoil settings and random seed state. */
	ULimenProceduralRecoil();
	/** Registers replicated recoil properties. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** Applies a recoil impulse to the firing controller or pawn. */
	void ProcessRecoil(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon);
	/** Interpolates the accumulated recoil and applies this frame's change to the control rotation. */
	void UpdateRecoil(AController* Controller, float DeltaSeconds);
	/** Discards any accumulated recoil without changing the control rotation. */
	void ResetRecoil();
	
protected:
	UPROPERTY(EditDefaultsOnly, Category="Recoil")
	float RecoilSpeed; ///< Speed at which the view moves toward the recoil target.
	UPROPERTY(EditDefaultsOnly, Category="Recoil")
	float ReturnSpeed; ///< Speed at which recoil returns toward its resting rotation.
	UPROPERTY(EditDefaultsOnly, Category="Recoil")
	FFloatRange YawRange; ///< Random yaw offset range for each recoil impulse.
	UPROPERTY(EditDefaultsOnly, Category="Recoil")
	FFloatRange PitchRange; ///< Random pitch offset range for each recoil impulse.
	UPROPERTY(EditDefaultsOnly, Category="Recoil")
	FFloatRange RollRange; ///< Random roll offset range for each recoil impulse.
	
private:
	int32 RecoilSeed; ///< Seed synchronized to clients for reproducible recoil.
	FRandomStream RandomStream; ///< Random source used to choose recoil offsets.
	FRotator CurrentRecoil; ///< Recoil rotation currently applied.
	FRotator TargetRecoil; ///< Rotation the recoil interpolation is approaching.
	
	UFUNCTION(Client, Reliable)
	/** Sends the authoritative recoil seed to the owning client. */
	void Client_UpdateRecoilSeed(int32 NewSeed);
	/** Initializes the local random stream from the received seed. */
	void Client_UpdateRecoilSeed_Implementation(int32 NewSeed);
};
