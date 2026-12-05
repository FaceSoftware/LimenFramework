// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Perception/AISense.h"
#include "LimenAISense_Exposure.generated.h"



USTRUCT(BlueprintType)
struct FExposureSenseEvent
{
	GENERATED_BODY()
	
	using FSenseClass = class ULimenAISense_Exposure;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sense")
	float Magnitude;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sense")
	FVector EventLocation;
	
	FExposureSenseEvent() : Magnitude(FAISystem::InvalidRange), EventLocation(FAISystem::InvalidLocation) {}
	explicit FExposureSenseEvent(const FVector& InEventLocation, float InMagnitude = 0.f) : Magnitude(InMagnitude), EventLocation(InEventLocation) {}
	
	bool IsValid() const
	{
		return FMath::IsFinite(Magnitude) && !EventLocation.ContainsNaN()
			&& Magnitude != FAISystem::InvalidRange && EventLocation != FAISystem::InvalidLocation;
	}

	explicit operator bool() const
	{
		return IsValid();
	}
};


/**
 * 
 */
UCLASS()
class LIMENAI_API ULimenAISense_Exposure : public UAISense
{
	GENERATED_BODY()
	
public:
	static void ReportCustomEvent(UObject* WorldContextObject, const FVector& Location, float Magnitude = 0.f);
	
	ULimenAISense_Exposure();
	virtual void RegisterWrappedEvent(UAISenseEvent& PerceptionEvent) override;

	void RegisterEvent(const FExposureSenseEvent& Event);
	
	
protected:
	virtual float Update() override;
	
private:
	friend struct FLimenAITestAccess;
	TArray<FExposureSenseEvent> RegisteredEvents;
};
