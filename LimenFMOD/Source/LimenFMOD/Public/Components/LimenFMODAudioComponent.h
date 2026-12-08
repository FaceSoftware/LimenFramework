// Copyright © FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "FMODAmbientSound.h"
#include "LimenFMODAudioComponent.generated.h"


enum class EPauseReason : uint8;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
/** FMOD component that can follow the Limen game pause state. */
class LIMENFMOD_API ULimenFMODAudioComponent : public UFMODAudioComponent
{
	GENERATED_BODY()

public:
	/** Creates the component with world-pause handling enabled and auto-activation disabled. */
	ULimenFMODAudioComponent();
	/** Subscribes to the authoritative game mode's pause-state changes. */
	virtual void BeginPlay() override;
	/** Removes the game-mode pause-state subscription. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Enables or disables pausing FMOD playback with the game pause state. */
	UFUNCTION(BlueprintCallable)
	void SetPausePlaybackWithWorld(const bool bPause);

protected:
	/** Whether pause-state changes should pause this component's playback. */
	UPROPERTY(EditAnywhere)
	bool bPausePlaybackWithWorld;

private:
	/** Applies the game pause state when world-pause playback handling is enabled. */
	UFUNCTION()
	void GamePausedStateChanged(const bool bIsPaused);
};

UCLASS()
/** Ambient sound actor whose audio component uses Limen pause handling. */
class LIMENFMOD_API ALimenFMODAmbientSound : public AFMODAmbientSound
{
	GENERATED_BODY()

public:
	/** Replaces the default FMOD audio component with a Limen component. */
	explicit ALimenFMODAmbientSound(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
};
