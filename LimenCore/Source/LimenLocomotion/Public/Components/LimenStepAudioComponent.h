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

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENLOCOMOTION_API ULimenStepAudioComponent : public UAudioComponent
{
	GENERATED_BODY()

public:
	ULimenStepAudioComponent();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category="Limen")
	void PlayStepAudio();
	
protected:
	virtual UPhysicalMaterial* GetStepPhysicalMaterial() const;
	virtual FVector2D GetStepAudioDelayAndVolumeLevelForVelocity(const double Velocity) const;
	virtual USoundBase* GetStepSoundToPlay(const UPhysicalMaterial* PhysicalMaterial);

private:
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	TArray<TSoftObjectPtr<ULimenCharacterMovementAudioData>> SoundSettingsList;
	/**
	 * @brief Whether to play audio in the 3D world's space or ignore spacial audio.
	 */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	bool bPlayIn3DSpace;
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	TEnumAsByte<ECollisionChannel> LineTraceCollisionChannel;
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
	
	TStrongObjectPtr<const ULimenCharacterMovementAudioData> CurrentAudioData;
	TStrongObjectPtr<const UPhysicalMaterial> CurrentPhysicalMaterial;
	TStrongObjectPtr<USoundBase> CurrentAudio;
	
	FTimerHandle StepsTimer;
	FCollisionQueryParams QueryParams;
	double PreviousVelocity;
	TWeakObjectPtr<UPawnMovementComponent> OwnerMovement;
	TWeakObjectPtr<UAIPerceptionSystem> AIPerceptionSystem;

	// Cache
	FVector2D CachedAudioDelayAndVolumeLevel;
	UPROPERTY()
	TObjectPtr<USoundBase> CachedStepSound;
	
	void RegisterAudioEventForAI() const;
};
