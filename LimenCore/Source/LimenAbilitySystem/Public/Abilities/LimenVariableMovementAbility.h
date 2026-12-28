// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenActiveAbility.h"
#include "LimenVariableMovementAbility.generated.h"


class ULimenStaminaAttribute;
class UCharacterMovementComponent;

/** Active ability that switches movement speeds and drains stamina while sprinting. */
UCLASS()
class LIMENABILITYSYSTEM_API ULimenVariableMovementAbility : public ULimenActiveAbility
{
	GENERATED_BODY()

public:	
	ULimenVariableMovementAbility();
	virtual void Initialize(AActor* InOwner) override;
	virtual void Tick(float DeltaTime) override;
	
	virtual bool CanActivateAbility() const override;

protected:
	/** Movement component whose speed is adjusted by this ability. */
	TWeakObjectPtr<UCharacterMovementComponent> CharacterMovementComponent;
	/** Whether the sprint movement mode is currently applied. */
	bool bIsSprinting;

	virtual void AbilityActivated(AController* Controller, APawn* Pawn) override;
	virtual void AbilityCancelled(AController* Controller, APawn* Pawn) override;

private:
	/** Maximum movement speed while sprinting upright. */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	float SprintSpeed;
	/** Maximum movement speed while sprinting crouched. */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	float CrouchSprintSpeed;
	/** Normal movement speed while upright. */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	float WalkSpeed;
	/** Normal movement speed while crouched. */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	float CrouchWalkSpeed;
	/**
	 * @brief Amount of stamina that sprint drains each second
	 */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	float SprintStaminaDrainRate;
	
	/** Stamina attribute consumed by sprinting. */
	UPROPERTY(Transient)
	TObjectPtr<ULimenStaminaAttribute> Stamina;

	/** Whether input currently requests sprinting. */
	bool bWantsToSprint;

	/** Applies the sprint speed appropriate for the pawn's posture. */
	void SetSprintMode();
	/** Applies the walking speed appropriate for the pawn's posture. */
	void SetWalkMode();
};
