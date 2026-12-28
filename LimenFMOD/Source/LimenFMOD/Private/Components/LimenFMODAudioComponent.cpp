// Copyright © FaceSoftware. All rights reserved.


#include "Components/LimenFMODAudioComponent.h"

#include "GameMode/LimenGameModeBase.h"


/** Sets the component's default pause and activation behavior. */
ULimenFMODAudioComponent::ULimenFMODAudioComponent()
{
	bPausePlaybackWithWorld = true;
	bAutoActivate = false;
}

/** Registers for pause changes on the authoritative Limen game mode. */
void ULimenFMODAudioComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner()->HasAuthority())
	{
		if (ALimenGameModeBase* GameMode = GetWorld()->GetAuthGameMode<ALimenGameModeBase>())
		{
			GameMode->OnGamePauseStateChanged.AddUniqueDynamic(this, &ThisClass::GamePausedStateChanged);
		}
	}
}

/** Unregisters from pause changes before component teardown. */
void ULimenFMODAudioComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetOwner()->HasAuthority())
	{
		if (ALimenGameModeBase* GameMode = GetWorld()->GetAuthGameMode<ALimenGameModeBase>())
		{
			GameMode->OnGamePauseStateChanged.RemoveDynamic(this, &ThisClass::GamePausedStateChanged);
		}
	}

	Super::EndPlay(EndPlayReason);
}

/** Sets whether game pause transitions affect this component's playback. */
void ULimenFMODAudioComponent::SetPausePlaybackWithWorld(const bool bPause)
{
	bPausePlaybackWithWorld = bPause;
}

/** Applies a pause transition when world-pause handling is enabled. */
void ULimenFMODAudioComponent::GamePausedStateChanged(const bool bIsPaused)
{
	if (bPausePlaybackWithWorld)
	{
		SetPaused(bIsPaused);
	}
}

/** Constructs the ambient sound with a Limen FMOD audio component. */
ALimenFMODAmbientSound::ALimenFMODAmbientSound(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass(TEXT("FMODAudioComponent0"), ULimenFMODAudioComponent::StaticClass()))
{
	
}
