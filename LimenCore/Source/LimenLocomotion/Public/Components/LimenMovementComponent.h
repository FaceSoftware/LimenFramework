// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "LimenMovementComponent.generated.h"



/**
 * @brief Character movement component adding sprint/slow walk modifiers, custom air strafing
 * and optional surfing on top of UCharacterMovementComponent.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENLOCOMOTION_API ULimenMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

	friend class FSavedMove_Limen;

public:
	/**
	 * @brief Walking speed modifier applied to the character's max walk speeds.
	 */
	enum class EWalkModifier
	{
		/** @brief Normal walking; uses the default max walk speeds. */
		None,
		/** @brief Reduced-speed walking. */
		SlowWalk,
		/** @brief Sprinting at maximum speed. */
		Sprint,
	};

	/** @brief Delegate broadcast with the new walk modifier whenever it changes. */
	DECLARE_MULTICAST_DELEGATE_OneParam(FWalkModifierUpdated, const EWalkModifier /* NewModifier */);
	/** @brief Broadcast when the walk modifier changes. */
	FWalkModifierUpdated OnWalkModifierChanged;

	/** @brief Constructor with default movement speeds and air strafing enabled. */
	explicit ULimenMovementComponent(const FObjectInitializer& InObjectInitializer);
	/** @brief Registers bEnableAirStrafing, bEnableSurfing and the walk modifier mirror for replication. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** @brief Sets up air strafing and applies the initial walk modifier (not on simulated proxies). */
	virtual void BeginPlay() override;
	/** @brief Optionally logs the current speed on the authority when bLogCurrentSpeed is set. */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	/** @brief Returns client prediction data that allocates FSavedMove_Limen instances. */
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;

	/**
	 * @brief Enables or disables sprint mode.
	 * @param bEnabled True to sprint, false to return to normal walking.
	 */
	void SetSprintMode(const bool bEnabled);
	/** @brief Returns whether the character is currently sprinting while walking. */
	bool IsSprinting() const;
	/**
	 * @brief Enables or disables slow walk mode.
	 * @param bEnabled True to slow walk, false to return to normal walking.
	 */
	void SetSlowWalkMode(const bool bEnabled);
	/** @brief Returns whether the character is currently slow walking on the ground. */
	bool IsSlowWalking() const;
	/**
	 * @brief Sets the walk modifier directly, applying the matching max speeds when it changes.
	 * @param NewModifier The new walk modifier.
	 */
	void SetWalkModifier(EWalkModifier NewModifier);
	/** @brief Returns the current walk modifier. */
	EWalkModifier GetWalkModifier() const;

	/**
	 * @brief Sets the maximum speed used while sprinting.
	 * @param NewSpeed The new sprint max speed.
	 */
	void SetMaxSprintSpeed(const float NewSpeed);
	/** @brief Returns the maximum speed used while sprinting. */
	float GetMaxSprintSpeed() const;
	/**
	 * @brief Sets the maximum speed used while crouched and sprinting.
	 * @param NewSpeed The new crouch sprint max speed.
	 */
	void SetCrouchSprintSpeed(const float NewSpeed);
	/** @brief Returns the maximum speed used while crouched and sprinting. */
	float GetCrouchSprintSpeed() const;

	/**
	 * @brief Enables or disables air strafing (replicated).
	 * @param bAllow True to allow air control via the custom air strafe physics.
	 */
	void SetAllowAirStrafing(const bool bAllow);
	/**
	 * @brief Enables or disables surfing (replicated).
	 * @param bAllow True to use the engine's slope sliding/surfing behavior.
	 */
	void SetAllowSurfing(const bool bAllow);

protected:
	/** @brief Maximum speed applied while sprinting. */
	UPROPERTY(EditDefaultsOnly, Category="Character Movement: Walking|Sprint")
	float SprintSpeed;
	/** @brief Maximum speed applied while crouched and sprinting. */
	UPROPERTY(EditDefaultsOnly, Category="Character Movement: Walking|Sprint")
	float CrouchSprintSpeed;
	/** @brief Whether sprint mode is active when play begins. */
	UPROPERTY(EditDefaultsOnly, Category="Character Movement: Walking|Sprint", meta=(EditCondition="!bSlowWalkEnabledByDefault"))
	bool bSprintingEnabledByDefault;

	/** @brief Maximum speed applied while slow walking. */
	UPROPERTY(EditDefaultsOnly, Category="Character Movement: Walking|Slow Walk")
	float SlowWalkSpeed;
	/** @brief Maximum speed applied while crouched and slow walking. */
	UPROPERTY(EditDefaultsOnly, Category="Character Movement: Walking|Slow Walk")
	float CrouchSlowWalkSpeed;
	/** @brief Whether slow walk mode is active when play begins. */
	UPROPERTY(EditDefaultsOnly, Category="Character Movement: Walking|Slow Walk", meta=(EditCondition="!bSprintingEnabledByDefault"))
	bool bSlowWalkEnabledByDefault;

	/** @brief Whether the custom air strafing physics is enabled (replicated). */
	UPROPERTY(EditDefaultsOnly, Category="Character Movement: Air Strafing", ReplicatedUsing=OnRep_EnableAirStrafing)
	bool bEnableAirStrafing;
	/** @brief Acceleration multiplier applied along the wish direction while air strafing. */
	UPROPERTY(EditDefaultsOnly, Category="Character Movement: Air Strafing")
	float AirAcceleration;
	/** @brief Maximum speed added by air strafing each frame. */
	UPROPERTY(EditDefaultsOnly, Category="Character Movement: Air Strafing")
	float MaxAirStrafeSpeed;
	/** @brief Whether to log the current speed on the authority every tick. */
	UPROPERTY(EditDefaultsOnly, Category="Character Movement: Air Strafing")
	bool bLogCurrentSpeed;

	/** @brief Whether jumping is allowed while crouched (also permits falling for double jumps). */
	UPROPERTY(EditDefaultsOnly, Category="Character Movement: Jumping / Falling")
	bool bAllowJumpingWhileCrouched;

	/** @brief Whether the engine's slope sliding/surfing behavior is used (replicated). */
	UPROPERTY(EditDefaultsOnly, Category="Character Movement: Surfing", Replicated)
	bool bEnableSurfing;

	/** @brief Decodes the sprint/slow walk custom flags from a compressed move and applies the modifier. */
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	/** @brief Runs the base falling physics then applies custom air strafing acceleration. */
	virtual void PhysFalling(float DeltaTime, int32 Iterations) override;
	/** @brief Adds acceleration along the horizontal wish direction while airborne, capped at MaxAirStrafeSpeed. */
	virtual void PhysAirStrafing(float DeltaTime, const int32 Iterations);
	/** @brief Allows jumping while crouched (and falling) when bAllowJumpingWhileCrouched is set. */
	virtual bool CanAttemptJump() const override;
	/** @brief Uses the engine slide vector only when surfing is enabled; otherwise skips slope sliding entirely. */
	virtual FVector ComputeSlideVector(const FVector& Delta, const float Time, const FVector& Normal, const FHitResult& Hit) const override;
	/** @brief Uses the engine's slope boosting; reached while falling when surfing is enabled. */
	virtual FVector HandleSlopeBoosting(const FVector& SlideResult, const FVector& Delta, const float Time, const FVector& Normal, const FHitResult& Hit) const override;

	/** @brief Applies the max walk speeds matching the new mode and broadcasts OnWalkModifierChanged. */
	virtual void OnWalkModeChanged(EWalkModifier NewMode);

private:
	/** @brief Current walk modifier state. */
	EWalkModifier WalkMode;

	/** @brief Walk modifier mirrored to simulated proxies; holds an EWalkModifier value. */
	UPROPERTY(ReplicatedUsing=OnRep_ReplicatedWalkMode)
	uint8 ReplicatedWalkMode;

	/** @brief MaxWalkSpeed value cached when a modifier is applied, restored when no modifier is active. */
	float MaxWalkSpeed_Cached;
	/** @brief MaxWalkSpeedCrouched value cached when a modifier is applied, restored when no modifier is active. */
	float MaxWalkSpeedCrouched_Cached;

	/** @brief AirControl value from before the air strafing override. */
	float AirControl_Original;
	/** @brief AirControlBoostMultiplier value from before the air strafing override. */
	float AirControlBoostMultiplier_Original;
	/** @brief AirControlBoostVelocityThreshold value from before the air strafing override. */
	float AirControlBoostVelocityThreshold_Original;
	/** @brief BrakingDecelerationFalling value from before the air strafing override. */
	float BrakingDecelerationFalling_Original;
	/** @brief Whether the air strafing override is currently applied. */
	bool bAirStrafingOverrideApplied;

	/**
	 * @brief Disables the engine's built-in air control so PhysAirStrafing fully owns airborne movement,
	 * or restores the original values when air strafing is disabled.
	 */
	void SetupAirStrafing();

	/** @brief Applies or restores the air strafing override after replication. */
	UFUNCTION()
	void OnRep_EnableAirStrafing();
	/** @brief Applies the replicated walk modifier on simulated proxies. */
	UFUNCTION()
	void OnRep_ReplicatedWalkMode();
};

/**
 * @brief Saved move that replicates the walk modifier through compressed custom flags.
 * Sprint uses FLAG_Custom_0 and SlowWalk uses FLAG_Custom_1.
 */
class FSavedMove_Limen : public FSavedMove_Character
{
public:
	using EWalkModifier = ULimenMovementComponent::EWalkModifier;
	/** @brief Walk modifier captured for this move. */
	EWalkModifier WalkModifier;

	/** @brief Constructor; initializes the walk modifier to None. */
	FSavedMove_Limen()
	{
		WalkModifier = EWalkModifier::None;
	}

	/** @brief Resets the base saved move state and the walk modifier. */
	virtual void Clear() override
	{
		FSavedMove_Character::Clear();
		WalkModifier = EWalkModifier::None;
	}

	/** @brief Packs the walk modifier into the custom flag bits of the compressed flags. */
	virtual uint8 GetCompressedFlags() const override
	{
		/**
		 * FLAG_Custom_0		= 0x10, -> Sprint
		 * FLAG_Custom_1		= 0x20, -> SlowWalk
		 * FLAG_Custom_2		= 0x40,
		 * FLAG_Custom_3		= 0x80,
		 */
		uint8 Result = FSavedMove_Character::GetCompressedFlags();

		switch (WalkModifier)
		{
		case EWalkModifier::SlowWalk: Result |= FLAG_Custom_1; break;
		case EWalkModifier::Sprint: Result |= FLAG_Custom_0; break;
		default: break;
		}

		return Result;
	}

	/** @brief Captures the character's current walk modifier into this move. */
	virtual void SetMoveFor(ACharacter* C, const float InDeltaTime, FVector const& NewAccel,
							FNetworkPredictionData_Client_Character& ClientData) override
	{
		FSavedMove_Character::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);

		if (const auto* Movement = Cast<ULimenMovementComponent>(C->GetCharacterMovement()))
		{
			WalkModifier = Movement->GetWalkModifier();
		}
	}

	/** @brief Restores this move's walk modifier onto the character before replaying it. */
	virtual void PrepMoveFor(ACharacter* C) override
	{
		FSavedMove_Character::PrepMoveFor(C);

		if (auto* Movement = Cast<ULimenMovementComponent>(C->GetCharacterMovement()))
		{
			Movement->SetWalkModifier(WalkModifier);
		}
	}

	/** @brief Only combines with another saved move when both carry the same walk modifier. */
	virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const override
	{
		if (!FSavedMove_Character::CanCombineWith(NewMove, InCharacter, MaxDelta)) return false;

		const auto* NewLimenMove = static_cast<const FSavedMove_Limen*>(NewMove.Get());
		return WalkModifier == NewLimenMove->WalkModifier;
	}
};


/**
 * @brief Client prediction data that allocates FSavedMove_Limen saved moves.
 */
class FNetworkPredictionData_Client_Limen : public FNetworkPredictionData_Client_Character
{
public:
	/** @brief Constructor forwarding to the base character prediction data. */
	explicit FNetworkPredictionData_Client_Limen(const UCharacterMovementComponent& ClientMovement) :
		FNetworkPredictionData_Client_Character(ClientMovement)
	{
	}

	/** @brief Allocates a new FSavedMove_Limen instance. */
	virtual FSavedMovePtr AllocateNewMove() override
	{
		return MakeShared<FSavedMove_Limen>();
	}
};
