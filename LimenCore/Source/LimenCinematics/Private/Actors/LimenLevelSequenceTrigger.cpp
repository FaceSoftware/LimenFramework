// Copyright Face Software. All Rights Reserved.


#include "Actors/LimenLevelSequenceTrigger.h"

#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"


ALimenLevelSequenceTrigger::ALimenLevelSequenceTrigger()
{
	PrimaryActorTick.bCanEverTick = false;

	bDestroyAfterFinish = true;
	bAllowMultipleExecution = false;
	bLoadSequenceOnLevelStart = true;
	bStartEnabled = true;
	if (UniqueId == NAME_None)
	{
		UniqueId = *FGuid::NewGuid().ToString();
	}

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetCollisionEnabled(CollisionEnabledType);
	RootComponent = TriggerBox;
}

void ALimenLevelSequenceTrigger::BeginPlay()
{
	Super::BeginPlay();

	TriggerBox->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::TriggerBoxBeginOverlap);
	const bool bConsumed = bWasTriggered && (!bAllowMultipleExecution || bDestroyAfterFinish);
	if (bLoadSequenceOnLevelStart && !bConsumed)
	{
		LoadSequence();
	}
	SetTriggerEnabled(bStartEnabled && !bConsumed);
}

void ALimenLevelSequenceTrigger::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	TriggerBox->OnComponentBeginOverlap.RemoveDynamic(this, &ThisClass::TriggerBoxBeginOverlap);
	SetTriggerEnabled(false);
	UnloadSequence();
	Super::EndPlay(EndPlayReason);
}

void ALimenLevelSequenceTrigger::SetTriggerEnabled(const bool bNewEnabled)
{
	bIsTriggerEnabled = bNewEnabled;
	TriggerEnabledStateChanged(bNewEnabled);
}

bool ALimenLevelSequenceTrigger::IsEnabled() const
{
	return bIsTriggerEnabled;
}

bool ALimenLevelSequenceTrigger::ShouldSaveData() const
{
	return true;
}

bool ALimenLevelSequenceTrigger::ShouldLoadData() const
{
	return true;
}

void ALimenLevelSequenceTrigger::PreDataSaved()
{
}

void ALimenLevelSequenceTrigger::PostDataSaved()
{
}

void ALimenLevelSequenceTrigger::PreDataLoaded()
{
}

void ALimenLevelSequenceTrigger::PostDataLoaded()
{
	if (!bAllowMultipleExecution && bWasTriggered || bDestroyAfterFinish && bWasTriggered)
	{
		SetTriggerEnabled(false);
		UnloadSequence();
	}
}

FName ALimenLevelSequenceTrigger::GetUniqueDeterministicId() const
{
	return UniqueId;
}

void ALimenLevelSequenceTrigger::TriggerBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                                        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
                                                        bool bFromSweep, const FHitResult& SweepResult)
{
	if (!bIsTriggerEnabled || !GetWorld() || GetWorld()->bIsTearingDown) return;
	if (!OtherActor) return;
	if (!OtherActor->GetClass()) return;
	if (!ActorsAllowedToTrigger.IsEmpty() && !ActorsAllowedToTrigger.Contains(OtherActor->GetClass())) return;

	if (!IsSequenceLoaded())
	{
		LoadSequence();
	}
	if (!IsSequenceLoaded()) return;
	bWasTriggered = true;
	PlaySequence();
	OnTriggered.Broadcast(OtherActor);
}

void ALimenLevelSequenceTrigger::TriggerEnabledStateChanged(const bool bEnabled)
{
	TriggerBox->SetCollisionEnabled(bEnabled ? CollisionEnabledType : CollisionDisabledType);
}

void ALimenLevelSequenceTrigger::SequenceFinished()
{
	if (bDestroyAfterFinish)
	{
		UnloadSequence();
	}
}

void ALimenLevelSequenceTrigger::LoadSequence()
{
	if (!LevelSequenceToPlay || !GetWorld() || GetWorld()->bIsTearingDown) return;
	UnloadSequence();

	ALevelSequenceActor* SequenceActor = nullptr;
	auto* SequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(this,
																		  LevelSequenceToPlay,
																		  SequencePlaybackSettings,
																		  SequenceActor);
	if (!IsValid(SequencePlayer) || !IsValid(SequenceActor))
	{
		if (IsValid(SequenceActor)) SequenceActor->Destroy();
		return;
	}
	SequenceActorWeakPtr = SequenceActor;
	SequencePlayerStrongPtr = TStrongObjectPtr(SequencePlayer);
	SequencePlayerStrongPtr->OnNativeFinished.BindUObject(this, &ThisClass::SequenceFinished);
}

void ALimenLevelSequenceTrigger::UnloadSequence()
{
	if (SequencePlayerStrongPtr.IsValid())
	{
		SequencePlayerStrongPtr->OnNativeFinished.Unbind();
		SequencePlayerStrongPtr->Stop();
	}
	if (SequenceActorWeakPtr.IsValid())
	{
		SequenceActorWeakPtr->Destroy();
		SequenceActorWeakPtr.Reset();
	}
	if (SequencePlayerStrongPtr.IsValid())
	{
		SequencePlayerStrongPtr.Reset();
	}
}

void ALimenLevelSequenceTrigger::PlaySequence()
{
	if (!IsSequenceLoaded()) return;

	SequencePlayerStrongPtr->Play();
	SetTriggerEnabled(bAllowMultipleExecution);
}

bool ALimenLevelSequenceTrigger::IsSequenceLoaded() const
{
	return SequencePlayerStrongPtr.IsValid() && SequenceActorWeakPtr.IsValid();
}
