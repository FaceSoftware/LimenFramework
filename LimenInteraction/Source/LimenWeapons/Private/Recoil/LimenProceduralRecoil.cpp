// Fill out your copyright notice in the Description page of Project Settings.


#include "Recoil/LimenProceduralRecoil.h"

#include "GameFramework/Controller.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"


ULimenProceduralRecoil::ULimenProceduralRecoil()
{
	RecoilSeed = FMath::Rand32();
	RecoilSpeed = 15.f;
	ReturnSpeed = 5.f;
	YawRange = FFloatRange(0.f, 0.f);
	PitchRange = FFloatRange(0.f, 0.f);
	RollRange = FFloatRange(0.f, 0.f);
	CurrentRecoil = FRotator::ZeroRotator;
	TargetRecoil = FRotator::ZeroRotator;
}

void ULimenProceduralRecoil::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	constexpr FDoRepLifetimeParams Params(COND_None, REPNOTIFY_OnChanged, true);
	
	// DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, RecoilSeed, Params)
}

void ULimenProceduralRecoil::ProcessRecoil(AController* Controller, APawn* Pawn, ALimenWeapon* Weapon)
{
	if (!YawRange.HasLowerBound() || !YawRange.HasUpperBound() ||
		!PitchRange.HasLowerBound() || !PitchRange.HasUpperBound() ||
		!RollRange.HasLowerBound() || !RollRange.HasUpperBound()) { return; }
	
	RecoilSeed = FMath::Rand32();
	Client_UpdateRecoilSeed(RecoilSeed);
	RandomStream.Initialize(RecoilSeed);
	// MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, RecoilSeed, this)

	const float Pitch = RandomStream.FRandRange(PitchRange.GetLowerBoundValue(), PitchRange.GetUpperBoundValue());
	const float Yaw = RandomStream.FRandRange(YawRange.GetLowerBoundValue(), YawRange.GetUpperBoundValue());
	const float Roll = RandomStream.FRandRange(RollRange.GetLowerBoundValue(), RollRange.GetUpperBoundValue());
	TargetRecoil += FRotator(Pitch, Yaw, Roll);
}

void ULimenProceduralRecoil::UpdateRecoil(AController* Controller, const float DeltaSeconds)
{
	if (!Controller) { return; }

	const FRotator PreviousRecoil = CurrentRecoil;
	if (ReturnSpeed > 0.f)
	{
		TargetRecoil = FMath::RInterpTo(TargetRecoil, FRotator::ZeroRotator, DeltaSeconds, ReturnSpeed);
	}
	CurrentRecoil = FMath::RInterpTo(CurrentRecoil, TargetRecoil, DeltaSeconds, RecoilSpeed);

	if (const FRotator Delta = (CurrentRecoil - PreviousRecoil).GetNormalized(); !Delta.IsZero())
	{
		Controller->SetControlRotation(Controller->GetControlRotation() + Delta);
	}
}

void ULimenProceduralRecoil::ResetRecoil()
{
	CurrentRecoil = FRotator::ZeroRotator;
	TargetRecoil = FRotator::ZeroRotator;
}

void ULimenProceduralRecoil::Client_UpdateRecoilSeed_Implementation(const int32 NewSeed)
{
	RandomStream.Initialize(NewSeed);
}
