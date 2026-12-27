// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "LimenInteractableComponent.h"
#include "LimenCinematicInteractableComponent.generated.h"


class ALimenGameplayActor;
class UCameraComponent;

/**
 * @brief Cinematic only work when a PlayerController interacts. For AIControllers this will behave as a normal.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENINTERACTION_API ULimenCinematicInteractableComponent : public ULimenInteractableComponent
{
	GENERATED_BODY()

public:
	/** Broadcast when a player-controlled cinematic begins. */
	DECLARE_MULTICAST_DELEGATE_TwoParams(FCinematicDelegate,
										 APlayerController* /* PlayerController */,
										 APawn* /* PlayerPawn */);

	/** Broadcast when the cinematic sequence begins. */
	FCinematicDelegate OnCinematicStart;
	/** Broadcast when the cinematic sequence ends. */
	FCinematicDelegate OnCinematicEnd;
	/** Broadcast when interaction triggers the cinematic. */
	FCinematicDelegate OnCinematicTriggered;
	
	/** Creates a cinematic interactable and its scene components. */
	ULimenCinematicInteractableComponent();
	/** Attaches the cinematic camera and item socket to their configured parent. */
	void AttachSubComponents();

	/** Creates the component's cinematic subcomponents when the owner is constructed. */
	virtual void OnComponentCreated() override;
	/** Completes a pending cinematic shutdown before the component leaves play. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
#if WITH_EDITOR
	/** Reattaches subcomponents after an editable property changes. */
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	/** Assigns the actor displayed in the cinematic item socket. */
	UFUNCTION(BlueprintCallable)
	void AddItem(ALimenGameplayActor* Item);
	/** Sets the relative transform of the item socket. */
	UFUNCTION(BlueprintCallable)
	void SetItemRelativeTransform(const FTransform& NewTransform);
	
	/** Starts the cinematic for an eligible player-controller interaction. */
	virtual void Interact(AController* InController, APawn* InPawn) override;

	/** Notifies the component that its cinematic interaction has been triggered. */
	UFUNCTION(BlueprintCallable)
	void NotifyInteract();

	/** Switches the player to the cinematic camera and records the original view target. */
	UFUNCTION(BlueprintCallable)
	virtual void StartCinematic(APlayerController* InPlayerController, APawn* InPlayerPawn);
	/** Ends the cinematic and restores the player's original view target. */
	UFUNCTION(BlueprintCallable)
	virtual void StopCinematic();

protected:
	/** Camera used as the player view target during the cinematic. */
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UCameraComponent> CinematicCamera;
	/** Scene socket used to position the cinematic item actor. */
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<USceneComponent> ItemSocket;
	
	/** Camera transform relative to its attachment parent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FTransform CinematicCameraOffset;
	
	/** Item socket transform relative to its attachment parent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FTransform ItemSocketTransform;

	/** View-target transition configuration used when starting or stopping the cinematic. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FViewTargetTransitionParams TransitionParameters;

	/** Returns the player controller currently associated with the cinematic. */
	APlayerController* GetCurrentPlayerController() const;
	/** Returns the pawn currently associated with the cinematic. */
	APawn* GetCurrentPawn() const;
	/** Returns the actor assigned to the cinematic item socket. */
	ALimenGameplayActor* GetItemActor() const;

	/** Extension hook called after cinematic startup state is applied. */
	virtual void OnCinematicStarted();
	/** Extension hook called after cinematic shutdown state is applied. */
	virtual void OnCinematicStopped();
	
private:
	/** Attachment rules used when parenting the cinematic camera. */
	static const FAttachmentTransformRules CameraAttachmentRules;
	/** Attachment rules used when parenting the item socket. */
	static const FAttachmentTransformRules ItemSocketAttachmentRules;
	
	/** Player controller currently viewing the cinematic. */
	UPROPERTY()
	TWeakObjectPtr<APlayerController> PlayerController;
	/** Pawn associated with the cinematic player. */
	UPROPERTY()
	TWeakObjectPtr<APawn> PlayerPawn;
	/** View target restored when the cinematic ends. */
	UPROPERTY()
	TWeakObjectPtr<AActor> PlayerOriginalViewTarget;

	/** Actor currently displayed at the item socket. */
	UPROPERTY()
	TWeakObjectPtr<ALimenGameplayActor> ItemActor;

	/** Timer delaying the cinematic cleanup until the view blend finishes. */
	FTimerHandle CinematicStopTimerHandle;
	/** Applies the cinematic shutdown state, notifies listeners and resets references. */
	void FinishCinematic();
};
