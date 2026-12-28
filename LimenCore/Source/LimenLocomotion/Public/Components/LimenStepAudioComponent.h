// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CollisionQueryParams.h"
#include "Components/AudioComponent.h"
#include "DataAssets/LimenCharacterMovementAudioData.h"
#include "LimenStepAudioComponent.generated.h"


class UPawnMovementComponent;
struct FCollisionQueryParams;
class UAIPerceptionSystem;
enum class EHumanMovementSound : uint8;
class ULimenCharacterMovementAudioData;
class UPhysicalMaterial;
class USoundAttenuation;

/**
 * @brief Audio component that plays footstep sounds based on the owner's movement speed
 * and the physical material below it, and registers noise events with the AI perception system.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENLOCOMOTION_API ULimenStepAudioComponent : public UAudioComponent
{
	GENERATED_BODY()

public:
	/** @brief Constructor; ticks at 32 Hz on the game thread with multiple instances allowed. */
	ULimenStepAudioComponent();
	/** @brief Caches the owner's movement component and the AI perception system, and configures trace params. */
	virtual void BeginPlay() override;
	/** @brief Clears the step timer and releases all cached references. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	/** @brief Updates step delay, volume and sound while moving, and schedules the next step when none is pending. */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** @brief Plays the currently cached step sound and registers an AI noise event when fast enough. */
	UFUNCTION(BlueprintCallable, Category="Limen")
	void PlayStepAudio();
	
protected:
	/** @brief Line-traces below the owner to find the physical material of the ground. */
	virtual UPhysicalMaterial* GetStepPhysicalMaterial() const;
	/**
	 * @brief Interpolates step delay and volume level for a given velocity from StepsSoundDelayBySpeed.
	 * @param Velocity Current movement speed.
	 * @return X is the delay between steps, Y is the volume multiplier.
	 */
	virtual FVector2D GetStepAudioDelayAndVolumeLevelForVelocity(const double Velocity) const;
	/**
	 * @brief Finds the step sound configured for a physical material.
	 * @param PhysicalMaterial Material to look up in SoundSettingsList.
	 * @return The matching sound, or nullptr when no entry matches.
	 */
	virtual USoundBase* GetStepSoundToPlay(const UPhysicalMaterial* PhysicalMaterial);

private:
	/** @brief Audio data assets mapping physical materials to step sounds and attenuation. */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	TArray<TSoftObjectPtr<ULimenCharacterMovementAudioData>> SoundSettingsList;
	/**
	 * @brief Whether to play audio in the 3D world's space or ignore spacial audio.
	 */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	bool bPlayIn3DSpace;
	/** @brief Collision channel used for the ground trace below the owner. */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	TEnumAsByte<ECollisionChannel> LineTraceCollisionChannel;
	/** @brief Extra distance traced below the owner's bounds when looking for the ground material. */
	UPROPERTY(EditDefaultsOnly, Category="Limen", meta=(ClampMin="0"))
	double LineTraceTolerance;
	/**
	 * @brief The key should be the owner's velocity and the value should be a 2D Vector
	 * with X as the delay of the sound of the steps at that velocity and Y as the sound multiplier.
	 * It will interpolate linearly between the above / below index of the map.
	 */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	TMap<double, FVector2D> StepsSoundDelayBySpeed;

	/**
	 * @brief The speed which this component will start to register audio events with the AI system.
	 * Values below the specified will not register any audio events.
	 */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	double MinimumSilentSpeed;
	
	/** @brief Audio data asset currently in use, kept alive while its sound plays. */
	TStrongObjectPtr<const ULimenCharacterMovementAudioData> CurrentAudioData;
	/** @brief Physical material of the ground detected on the last tick. */
	TStrongObjectPtr<const UPhysicalMaterial> CurrentPhysicalMaterial;
	/** @brief Sound to play on the next step, kept alive while playing. */
	TStrongObjectPtr<USoundBase> CurrentAudio;
	
	/** @brief Timer driving delayed step playback between ticks. */
	FTimerHandle StepsTimer;
	/** @brief Trace parameters for the ground material line trace; ignores the owner and returns physical materials. */
	FCollisionQueryParams QueryParams;
	/** @brief Owner's pawn movement component providing velocity. */
	TWeakObjectPtr<UPawnMovementComponent> OwnerMovement;
	/** @brief AI perception system used to register noise events. */
	TWeakObjectPtr<UAIPerceptionSystem> AIPerceptionSystem;

	// Cache
	/** @brief Last computed step delay (X) and volume multiplier (Y). */
	FVector2D CachedAudioDelayAndVolumeLevel;
	/** @brief Step sound cached from the last tick. */
	UPROPERTY()
	TObjectPtr<USoundBase> CachedStepSound;
	/** @brief Attenuation authored on this component, restored when the surface's audio data has none. */
	UPROPERTY()
	TObjectPtr<USoundAttenuation> AuthoredAttenuation;
	
	/** @brief Registers a noise event with the AI perception system at the component's location. */
	void RegisterAudioEventForAI() const;
};
