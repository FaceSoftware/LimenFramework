// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Perception/AISenseConfig.h"
#include "LimenAISenseConfig_Exposure.generated.h"


/**
 * 
 */
UCLASS()
class LIMENAI_API ULimenAISenseConfig_Exposure : public UAISenseConfig
{
	GENERATED_BODY()
	
public:
	ULimenAISenseConfig_Exposure();
	virtual TSubclassOf<UAISense> GetSenseImplementation() const override;
	
	float GetScanRadius() const;
	float GetMinExposedDistance() const;
	float GetRayCount() const;
	float GetScanInterval() const;
	ECollisionChannel GetTraceChannel() const;
	
protected:
	// How far out to scan for open sightlines/exposure
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Exposure")
	float ScanRadius = 2000.0f;

	// Minimum unblocked distance for a direction to be flagged as "exposed"
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Exposure")
	float MinExposedDistance = 1200.0f;

	// Number of radial rays cast per scan (e.g., 16 rays = ~22.5 deg intervals)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Exposure")
	int32 RayCount = 16;

	// How often (in seconds) the sense scans the environment per AI
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Exposure")
	float ScanInterval = 0.5f;

	// How often (in seconds) the sense scans the environment per AI
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Exposure")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECollisionChannel::ECC_Visibility;

};
