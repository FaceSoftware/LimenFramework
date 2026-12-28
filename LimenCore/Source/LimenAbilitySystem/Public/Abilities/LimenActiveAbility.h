// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenAbilityBase.h"
#include "Engine/TimerHandle.h"
#include "LimenActiveAbility.generated.h"

class AController;


/** An ability that can be enabled, activated, cancelled, and placed on cooldown. */
UCLASS(Abstract)
class LIMENABILITYSYSTEM_API ULimenActiveAbility : public ULimenAbilityBase
{
	GENERATED_BODY()

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAbilityActivationDelegate, ULimenActiveAbility*, Ability);

public:
	/** Broadcast when the ability activation is multicast. */
	UPROPERTY(BlueprintAssignable, Category="Ability Events")
	FAbilityActivationDelegate OnAbilityActivated;
	/** Broadcast when the ability deactivation is multicast. */
	UPROPERTY(BlueprintAssignable, Category="Ability Events")
	FAbilityActivationDelegate OnAbilityDeactivated;

	/** @brief Initializes the ability's default cooldown and activation state. */
	ULimenActiveAbility();

	/** @brief Registers the replicated active state. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** @brief Initializes this ability for its owning actor. */
	virtual void Initialize(AActor* InOwner) override;
	/** @brief Clears this ability's owner and any pending timers. */
	virtual void Deinitialize(AActor* InOwner) override;
	/** @brief Forces this ability to stop, regardless of its normal deactivation rules. */
	virtual void ForceDeactivateAbility() override;
	/** Allows this ability to be activated. */
	virtual void Enable();
	/** Prevents activation and forces an active ability to deactivate. */
	virtual void Disable();
	
	/**
	 * @brief Called to activate an ability (e.g. jumping).
	 * @param Controller The controller that is controlling the pawn who activated this ability
	 * @param Pawn The pawn who activate this ability.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Abilities")
	void ActivateAbility(AController* Controller, APawn* Pawn);
	/**
	 * @brief Called to cancel an ability (e.g. jumping).
	 * @param Controller The controller that is controlling the pawn who canceled this ability
	 * @param Pawn The pawn who canceled this ability.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Abilities")
	void DeactivateAbility(AController* Controller, APawn* Pawn);
	/**
	 * @brief Sets the rules whether the ability can be activated.
	 * @return True if it can be activated, false if not.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Abilities")
	virtual bool CanActivateAbility() const;
	/**
	 * @brief Sets the rules whether the ability can be deactivated.
	 * @return True if it can be deactivated, false if not.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Abilities")
	virtual bool CanDeactivateAbility() const;

	/** @brief Returns the configured full cooldown duration in seconds. */
	UFUNCTION(BlueprintCallable, Category="Limen|Abilities")
	float GetFullCooldownTime() const;
	
	/** @brief Returns the remaining cooldown duration in seconds. */
	UFUNCTION(BlueprintCallable, Category="Limen|Abilities")
	float GetRemainingCooldownTime() const;

	/** @brief Returns whether this ability is currently active. */
	UFUNCTION(BlueprintCallable, Category="Limen|Abilities")
	bool IsActive() const;
	/** @brief Returns whether this ability is currently enabled for activation. */
	UFUNCTION(BlueprintCallable, Category="Limen|Abilities")
	bool IsEnabled() const;
	/** @brief Returns whether this ability is currently on cooldown. */
	UFUNCTION(BlueprintCallable, Category="Limen|Abilities")
	bool IsOnCooldown() const;
	
protected:
	/**
	 * @brief The cooldown time that must pass before activating this ability again
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Ability Parameters", meta=(ClampMin="0"))
	float AbilityCooldown;
	/** Delay between the activation request and ability effect. */
	UPROPERTY(EditDefaultsOnly, Category="Ability Parameters", meta=(ClampMin="0"))
	float AbilityActivationDelay;
	/**
	 * @brief Whether this ability is deactivated instantly.
	 * False if ability must be manually deactivated, true otherwise.
	 */
	UPROPERTY(EditDefaultsOnly, Category="Ability Parameters")
	bool bIsOneShot;
	/** Initial enabled state restored when the ability is initialized. */
	UPROPERTY(EditDefaultsOnly, Category="Ability Parameters")
	bool bStartEnabled;

	/** Marks the current cooldown as complete. */
	void SetCooldownOver();

	/** Override point for applying the ability's activated behavior. */
	virtual void AbilityActivated(AController* Controller, APawn* Pawn);
	/** Override point for applying the ability's cancellation behavior. */
	virtual void AbilityCancelled(AController* Controller, APawn* Pawn);

private:
	/** Timer tracking the remaining cooldown. */
	FTimerHandle AbilityCooldownTimer;
	/** Timer tracking a delayed activation request. */
	FTimerHandle AbilityTimerHandle;
	/** Whether the ability may be activated without waiting for cooldown. */
	bool bIsCooldownOver;
	/** Whether this ability is currently active. */
	UPROPERTY(Replicated, Transient)
	bool bIsActive;
	/** Whether activation is currently permitted. */
	bool bIsEnabled;

	/** Completes activation after any configured delay and notifies listeners. */
	void AbilityActivated_Wrapper(AController* Controller, APawn* Pawn);
	/** Starts the cooldown timer, if the configured duration is positive. */
	void StartCooldownTimer();
	/** Sets the active state and marks it for replication. */
	void SetActiveState(const bool bNewIsActive);
	/** Deactivates the ability without consulting CanDeactivateAbility. */
	void PerformDeactivation(AController* Controller, APawn* Pawn);

	/** Replicates activation notification to all clients. */
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_AbilityActivated(AController* Controller, APawn* Pawn);
	/** Replicates deactivation notification to all clients. */
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_AbilityDeactivated(AController* Controller, APawn* Pawn);
};
