// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BlueprintLibraries/LimenCoreStatics.h"
#include "Camera/CameraShakeSourceComponent.h"
#include "LimenCameraShakeComponent.generated.h"


class UPawnMovementComponent;
class UCameraShakeBase;
class UWaveOscillatorCameraShakePattern;
class UPerlinNoiseCameraShakePattern;


/**
 * @brief Camera shake source component that scales its shake intensity with the owner pawn's speed.
 * The shake scale is interpolated between SlowestSpeedScale and FastestSpeedScale based on velocity length.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENLOCOMOTION_API ULimenCameraShakeComponent : public UCameraShakeSourceComponent
{
	GENERATED_BODY()

public:
	/** @brief Constructor; enables ticking at 64 Hz and auto-activation. */
	explicit ULimenCameraShakeComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	/** @brief Caches the owner's movement component velocity and starts or stops the shake to match activation state. */
	virtual void BeginPlay() override;
	/** @brief Updates the running shake's scale when the pawn's speed has changed meaningfully. */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** @brief Starts the configured camera shake from this source on the owner's player camera manager. */
	virtual void Activate(bool bReset) override;
	/** @brief Stops and destroys the running camera shake instance, if any. */
	virtual void Deactivate() override;

protected:
	/** @brief Speed-to-scale mapping at the slowest end: A is the reference speed, B the shake scale there. */
	UPROPERTY(EditAnywhere, Category="Limen")
	FPair SlowestSpeedScale;
	/** @brief Speed-to-scale mapping at the fastest end: A is the reference speed, B the shake scale there. */
	UPROPERTY(EditAnywhere, Category="Limen")
	FPair FastestSpeedScale;

	/** @brief Handle of the camera shake instance started from this source. */
	UPROPERTY()
	TObjectPtr<UCameraShakeBase> CameraShakePtr;
	
	/** @brief Returns the owner's current speed, or an unset optional when velocity is unavailable. */
	TOptional<const float> GetSpeed() const;

private:
	/** @brief Cached Perlin noise pattern of the running shake, if the root pattern is one. */
	UPROPERTY()
	TObjectPtr<UPerlinNoiseCameraShakePattern> PerlinNoisePattern;
	/** @brief Cached wave oscillator pattern of the running shake, if the root pattern is one. */
	UPROPERTY()
	TObjectPtr<UWaveOscillatorCameraShakePattern> WaveOscillatorPattern;

	/** @brief Owner's pawn movement component, used for velocity access. */
	TWeakObjectPtr<UPawnMovementComponent> MovementComponent;

	/** @brief Direct pointer to the movement component's velocity; nullptr until BeginPlay. */
	const FVector* VelocityPtr;
	/** @brief Last speed used to compute the shake scale; forces an update when set to -1. */
	float CachedSpeed;
};
