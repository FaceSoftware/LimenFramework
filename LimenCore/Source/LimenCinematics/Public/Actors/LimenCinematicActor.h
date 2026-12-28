// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenGameplayActor.h"
#include "Engine/Scene.h"
#include "Camera/PlayerCameraManager.h"
#include "LimenCinematicActor.generated.h"


class ALimenPlayerCharacter;
class UCameraComponent;

/** Base actor for controlling a cinematic view target. */
UCLASS(Abstract, Blueprintable)
class LIMENCINEMATICS_API ALimenCinematicActor : public ALimenGameplayActor
{
	GENERATED_BODY()

public:
	/** Name assigned to the primary camera component. */
	static const FName MainCameraComponentName;

	/** Creates the cinematic actor and its default components. */
	explicit ALimenCinematicActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** Initializes cinematic state when play begins. */
	virtual void BeginPlay() override;
	/** Restores any view target changed by this actor before ending play. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Starts the cinematic for the specified player controller. */
	virtual void StartCinematic(APlayerController* InPlayerController);
	/** Stops the cinematic and restores the original view target. */
	virtual void StopCinematic();
	/** Cancels the cinematic immediately. */
	virtual void CancelCinematic();

	/** Returns whether this actor currently controls a cinematic. */
	bool IsCinematicPlaying() const;

	/** Returns the view target that was active before the cinematic began. */
	AActor* GetOriginalViewTarget() const;

	/** Returns the post-process settings applied to cinematic cameras. */
	const FPostProcessSettings& GetPostProcessSettings() const;
	/** Sets the post-process settings applied to cinematic cameras. */
	void SetPostProcessSettings(const FPostProcessSettings& NewSettings);

protected:
	/** Camera used as the cinematic view target. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UCameraComponent> CameraComponent;
	
	/** Transition settings used when switching to the cinematic view. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FViewTargetTransitionParams ViewTargetInTransitionParams;
	/** Transition settings used when restoring the original view. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FViewTargetTransitionParams ViewTargetOutTransitionParams;
	
	/** Post-process settings applied to cinematic cameras when enabled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(EditCondition="bOverrideCamerasPostProcessSettings"))
	FPostProcessSettings CinematicCamerasPostProcessSettings;
	/** Whether cinematic cameras use the configured post-process settings. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bOverrideCamerasPostProcessSettings;
	
	/** Called after this actor becomes the active view target. */
	virtual void OnViewTargetSetToSelf();
	/** Called after the original view target has been restored. */
	virtual void OnViewTargetRestored();

	/** Blueprint event called when the cinematic starts. */
	UFUNCTION(BlueprintImplementableEvent)
	void CinematicStart();

private:
	/** View target saved before this actor takes control. */
	TWeakObjectPtr<AActor> OriginalViewTarget;
	/** Controller whose view is currently controlled by this cinematic. */
	TWeakObjectPtr<APlayerController> CinematicContextPlayerController;
	
	/** Timer used to complete view-target transitions. */
	FTimerHandle ViewTargetTransitionTimerHandle;
	/** Whether this actor currently owns the cinematic view. */
	bool bIsCinematicPlaying;

	/** Cameras discovered and managed by this cinematic actor. */
	UPROPERTY()
	TArray<UCameraComponent*> CinematicCameras;
	
	/** Internal handler for making this actor the active view target. */
	void OnViewTargetSetToSelf_Internal();
	/** Internal handler for restoring the original view target. */
	void OnViewTargetRestored_Internal();
};
