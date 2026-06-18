// Fill out your copyright notice in the Description page of Project Settings.


#include "Recoil/LimenProceduralRecoil.h"

#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"


ULimenProceduralRecoil::ULimenProceduralRecoil()
{
	RecoilSeed = FMath::Rand32();
}

void ULimenProceduralRecoil::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	constexpr FDoRepLifetimeParams Params(COND_None, REPNOTIFY_OnChanged, true);
	
	// DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, RecoilSeed, Params)
}

void ULimenProceduralRecoil::ProcessRecoil(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon)
{
	check(YawRange.HasLowerBound() && YawRange.HasUpperBound())
	check(PitchRange.HasLowerBound() && PitchRange.HasUpperBound())
	check(RollRange.HasLowerBound() && RollRange.HasUpperBound())
	
	RecoilSeed = FMath::Rand32();
	Client_UpdateRecoilSeed(RecoilSeed);
	RandomStream.Initialize(RecoilSeed);
	// MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, RecoilSeed, this)
}

void ULimenProceduralRecoil::Client_UpdateRecoilSeed_Implementation(const int32 NewSeed)
{
	RandomStream.Initialize(NewSeed);
}
