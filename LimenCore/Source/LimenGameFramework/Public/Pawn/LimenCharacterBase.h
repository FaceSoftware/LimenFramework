// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "LimenCharacterBase.generated.h"


class ALimenPlayerControllerBase;
class ULimenVariableMovementAbility;
class ULimenAbilityComponent;
class ALimenPlayerStateBase;
struct FNotificationParams;
struct FInputActionInstance;
class UInputAction;

/** Broadcast when a character's crouched state changes. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCharacterCrouchDelegate, const bool, bIsCrouched);
/** Delegate for character input-related notifications. */
DECLARE_MULTICAST_DELEGATE(FInputDelegate);

/**
 * Base class for the LimenCharacter, only includes locomotion
 * and is able to queue notifications if the controller class is the LimenPlayerController.
 */
UCLASS(Blueprintable)
class LIMENGAMEFRAMEWORK_API ALimenCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:	
	/** Creates the character with the Limen movement component and ability component. */
	explicit ALimenCharacterBase(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
	/** Performs character startup initialization. */
	virtual void BeginPlay() override;
	/** Refreshes cached controller and player-state references when control changes. */
	virtual void NotifyControllerChanged() override;
	/** Enables input and activates the input component, if any, for this player. */
	virtual void EnableInput(APlayerController* InPlayerController) override;
	/** Disables input and deactivates the input component, if any, for this player. */
	virtual void DisableInput(APlayerController* InPlayerController) override;
	/** Activates the ability component when the character is possessed. */
	virtual void PossessedBy(AController* NewController) override;

	/** Applies cinematic state to the character and optionally affects HUD and movement. */
	virtual void SetCinematicMode(bool bInCinematicMode, bool bHidePlayer, bool bAffectsHUD, bool bAffectsMovement, bool bAffectsTurning);
	
	/** Queues a notification for this character's player, if supported by its controller. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category="Limen|Notifications")
	virtual bool QueueNotification(const FNotificationParams& InParams);
	
	/**
	 * @brief Getter for the player controller associated with this character.
	 * @return The player controller associated with this character.
	 */
	ALimenPlayerControllerBase* GetLimenBasePlayerController() const;
	
	/** Returns this character's ability component. */
	UFUNCTION(BlueprintCallable, Category="Limen|Character")
	ULimenAbilityComponent* GetAbilityComponent() const;

	/** Returns the cached player controller associated with this character. */
	APlayerController* GetPlayerController() const;

	/** Traces from the character's eyes and returns the hit location or maximum-range point. */
	UFUNCTION(BlueprintCallable)
	FVector GetLookTarget(const float MaxDistance) const;

protected:
	/** Ability component owned by this character. */
	UPROPERTY(EditAnywhere, Category="Limen", BlueprintReadOnly)
	TObjectPtr<ULimenAbilityComponent> AbilityComponent;

	/** Determines whether jumping is currently allowed. */
	virtual bool CanJumpInternal_Implementation() const override;
	
	/** Returns the cached Limen player state associated with this character. */
	ALimenPlayerStateBase* GetLimenBasePlayerState() const;
	/** Hook for configuring the ability component after it is ready. */
	virtual void SetupAbilityComponent(ULimenAbilityComponent* InAbilityComponent);
	
	/** Applies cinematic-mode state on all network clients. Overrides should call Super to keep the Limen HUD handling. */
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_SetCinematicMode(bool bInCinematicMode, bool bAffectsHUD, bool bAffectsMovement, bool bAffectsTurning);

private:
	/** Cached Limen player controller. */
	UPROPERTY()
	TWeakObjectPtr<ALimenPlayerControllerBase> LimenBasePlayerController;
	/** Cached Limen player state. */
	UPROPERTY()
	TWeakObjectPtr<ALimenPlayerStateBase> LimenBasePlayerState;
	/** Cached player controller. */
	UPROPERTY()
	TWeakObjectPtr<APlayerController> PlayerController;

	/** Binds the ability component's ready callback and activates it when appropriate. */
	void SetupAbilityComponentInternal(ULimenAbilityComponent* InAbilityComponent);
};
