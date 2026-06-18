// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/LimenReplicatedUObject.h"
#include "LimenProceduralRecoil.generated.h"


class ALimenWeapon;

/**
 * 
 */
UCLASS()
class LIMENWEAPONS_API ULimenProceduralRecoil : public ULimenReplicatedUObject
{
	GENERATED_BODY()
	
public:
	ULimenProceduralRecoil();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	void ProcessRecoil(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon);
	
protected:
	UPROPERTY(EditDefaultsOnly, Category="Recoil")
	float RecoilSpeed;
	UPROPERTY(EditDefaultsOnly, Category="Recoil")
	float ReturnSpeed;
	UPROPERTY(EditDefaultsOnly, Category="Recoil")
	FFloatRange YawRange;
	UPROPERTY(EditDefaultsOnly, Category="Recoil")
	FFloatRange PitchRange;
	UPROPERTY(EditDefaultsOnly, Category="Recoil")
	FFloatRange RollRange;
	
private:
	int32 RecoilSeed;
	FRandomStream RandomStream;
	FRotator CurrentRecoil;
	FRotator TargetRecoil;
	
	UFUNCTION(Client, Reliable)
	void Client_UpdateRecoilSeed(int32 NewSeed);
	void Client_UpdateRecoilSeed_Implementation(int32 NewSeed);
};
