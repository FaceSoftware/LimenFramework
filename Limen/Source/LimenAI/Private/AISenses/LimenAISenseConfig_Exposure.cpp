// Fill out your copyright notice in the Description page of Project Settings.


#include "AISenses/LimenAISenseConfig_Exposure.h"

#include "AISenses/LimenAISense_Exposure.h"


ULimenAISenseConfig_Exposure::ULimenAISenseConfig_Exposure()
{
}

TSubclassOf<UAISense> ULimenAISenseConfig_Exposure::GetSenseImplementation() const
{
	// return Super::GetSenseImplementation();
	return ULimenAISense_Exposure::StaticClass();
}

float ULimenAISenseConfig_Exposure::GetScanRadius() const
{
	return ScanRadius;
}

float ULimenAISenseConfig_Exposure::GetMinExposedDistance() const
{
	return MinExposedDistance;
}

float ULimenAISenseConfig_Exposure::GetRayCount() const
{
	return RayCount;
}

float ULimenAISenseConfig_Exposure::GetScanInterval() const
{
	return ScanInterval;
}

ECollisionChannel ULimenAISenseConfig_Exposure::GetTraceChannel() const
{
	return TraceChannel;
}
