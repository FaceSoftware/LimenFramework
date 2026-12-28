// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Perception/AISenseConfig.h"
#include "LimenAISenseConfig_Exposure.generated.h"


/** Configuration for the radial exposure AI sense. */
UCLASS()
class LIMENAI_API ULimenAISenseConfig_Exposure : public UAISenseConfig
{
	GENERATED_BODY()
	
public:
	/** Creates the exposure-sense configuration with its default property values. */
	ULimenAISenseConfig_Exposure();
	/** Returns the AI sense class implemented by this configuration. */
	virtual TSubclassOf<UAISense> GetSenseImplementation() const override;
	/** Returns the maximum distance scanned from the listener's eyes. */
	float GetScanRadius() const;
	/** Returns the minimum unobstructed ray distance required to report exposure. */
	float GetMinExposedDistance() const;
	/** Returns the number of horizontal radial rays cast per scan. */
	float GetRayCount() const;
	/** Returns the configured interval between scans, in seconds. */
	float GetScanInterval() const;
	/** Returns the collision channel used by exposure line traces. */
	ECollisionChannel GetTraceChannel() const;
	
protected:
	/** Maximum ray length from the listener's eye viewpoint, in world units. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Exposure")
	float ScanRadius = 2000.0f;

	/** Minimum ray travel distance for a direction to be considered exposed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Exposure")
	float MinExposedDistance = 1200.0f;

	/** Number of evenly spaced horizontal rays cast during each scan. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Exposure")
	int32 RayCount = 16;

	/** Interval between environment scans, in seconds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Exposure")
	float ScanInterval = 0.5f;

	/** Collision channel queried by each exposure line trace. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Exposure")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECollisionChannel::ECC_Visibility;

};
