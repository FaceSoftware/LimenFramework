// Copyright © 2024 FaceSoftware. All rights reserved.


#include "Components/LimenDynamicLevelSequenceComponent.h"

#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "TimerManager.h"
#include "Engine/World.h"


ULimenDynamicLevelSequenceComponent::ULimenDynamicLevelSequenceComponent()
{
	bIsPlaying = false;
	bAutoActivate = true;
}

void ULimenDynamicLevelSequenceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnSetupComponent();
	
	Super::EndPlay(EndPlayReason);
}

void ULimenDynamicLevelSequenceComponent::Activate(bool bReset)
{
	if (!GetWorld() || !GetWorld()->IsGameWorld() || GetWorld()->bIsTearingDown)
	{
		return;
	}
	
	const bool bShouldActivate = ShouldActivate();
	Super::Activate(bReset);
	
	if (bReset)
	{
		UnSetupComponent();
		SetupComponent();
	}
	else if (bShouldActivate) 
	{
		SetupComponent();
	}
}

void ULimenDynamicLevelSequenceComponent::Deactivate()
{
	const bool bShouldDeactivate = !ShouldActivate();
	Super::Deactivate();

	if (bShouldDeactivate)
	{
		UnSetupComponent();
	}
}

bool ULimenDynamicLevelSequenceComponent::ShouldActivate() const
{
	if (!Super::ShouldActivate())
	{
		return false;
	}

	return !LevelSequenceAsset.IsNull();
}

void ULimenDynamicLevelSequenceComponent::PlaySequence()
{
	if (!IsActive() || !GetWorld() || !GetSequencePlayer())
	{
		return;
	}
	
	GetWorld()->GetTimerManager().ClearTimer(PendingPlayTimerHandle);
	PendingPlayTimerHandle = GetWorld()->GetTimerManager().SetTimerForNextTick(this, &ThisClass::PlaySequenceInternal);
}

void ULimenDynamicLevelSequenceComponent::StopSequence()
{
	if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(PendingPlayTimerHandle);
	if (!IsActive())
	{
		return;
	}
	
	if (!LevelSequence.IsValid() || !SequenceActor.IsValid())
	{
		return;
	}
	
	SequenceActor->GetSequencePlayer()->Stop();
	bIsPlaying = SequenceActor->GetSequencePlayer()->IsPlaying();
}

bool ULimenDynamicLevelSequenceComponent::IsPlaying() const
{
	return bIsPlaying;
}

ULevelSequencePlayer* ULimenDynamicLevelSequenceComponent::GetSequencePlayer() const
{
	return SequenceActor.IsValid() ? SequenceActor->GetSequencePlayer() : nullptr;
}

void ULimenDynamicLevelSequenceComponent::SequencePlay()
{
	bIsPlaying = true;
}

void ULimenDynamicLevelSequenceComponent::SequencePlayReverse()
{
	bIsPlaying = true;
}

void ULimenDynamicLevelSequenceComponent::SequenceStop()
{
	bIsPlaying = false;
}

void ULimenDynamicLevelSequenceComponent::SequencePause()
{
	bIsPlaying = false;
}

void ULimenDynamicLevelSequenceComponent::SequenceFinished()
{
	bIsPlaying = false;
}

void ULimenDynamicLevelSequenceComponent::SetupComponent()
{
	if (!GetWorld() || GetWorld()->bIsTearingDown || LevelSequenceAsset.IsNull()) return;
	LevelSequence = TStrongObjectPtr(LevelSequenceAsset.LoadSynchronous());
	if (!LevelSequence.IsValid()) return;
	SequenceActor = GetWorld()->SpawnActor<ALevelSequenceActor>();
	if (!SequenceActor.IsValid() || !SequenceActor->GetSequencePlayer())
	{
		UnSetupComponent();
		return;
	}
	
	SequenceActor->PlaybackSettings = PlaybackSettings;
	SequenceActor->GetSequencePlayer()->SetPlaybackSettings(PlaybackSettings);
	SequenceActor->SetSequence(LevelSequence.Get());
	SequenceActor->InitializePlayer();
	
	SequenceActor->GetSequencePlayer()->OnPlay.AddUniqueDynamic(this, &ULimenDynamicLevelSequenceComponent::SequencePlay);
	SequenceActor->GetSequencePlayer()->OnPlayReverse.AddUniqueDynamic(this, &ULimenDynamicLevelSequenceComponent::SequencePlayReverse);
	SequenceActor->GetSequencePlayer()->OnStop.AddUniqueDynamic(this, &ULimenDynamicLevelSequenceComponent::SequenceStop);
	SequenceActor->GetSequencePlayer()->OnPause.AddUniqueDynamic(this, &ULimenDynamicLevelSequenceComponent::SequencePause);
	SequenceActor->GetSequencePlayer()->OnFinished.AddUniqueDynamic(this, &ULimenDynamicLevelSequenceComponent::SequenceFinished);
}

void ULimenDynamicLevelSequenceComponent::UnSetupComponent()
{
	if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(PendingPlayTimerHandle);
	bIsPlaying = false;
	if (SequenceActor.IsValid() && SequenceActor->GetSequencePlayer())
	{
		SequenceActor->GetSequencePlayer()->OnPlay.RemoveDynamic(this, &ULimenDynamicLevelSequenceComponent::SequencePlay);
		SequenceActor->GetSequencePlayer()->OnPlayReverse.RemoveDynamic(this, &ULimenDynamicLevelSequenceComponent::SequencePlayReverse);
		SequenceActor->GetSequencePlayer()->OnStop.RemoveDynamic(this, &ULimenDynamicLevelSequenceComponent::SequenceStop);
		SequenceActor->GetSequencePlayer()->OnPause.RemoveDynamic(this, &ULimenDynamicLevelSequenceComponent::SequencePause);
		SequenceActor->GetSequencePlayer()->OnFinished.RemoveDynamic(this, &ULimenDynamicLevelSequenceComponent::SequenceFinished);
		SequenceActor->GetSequencePlayer()->Stop();
	}
	if (SequenceActor.IsValid()) SequenceActor->Destroy();
	SequenceActor.Reset();
	LevelSequence.Reset();
}

void ULimenDynamicLevelSequenceComponent::PlaySequenceInternal()
{
	if (!IsActive() || GetSequencePlayer() == nullptr)
	{
		return;
	}

	GetSequencePlayer()->Play();
	bIsPlaying = SequenceActor->GetSequencePlayer()->IsPlaying();
}
