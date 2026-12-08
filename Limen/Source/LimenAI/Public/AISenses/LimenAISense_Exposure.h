// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Perception/AISense.h"
#include "LimenAISense_Exposure.generated.h"



/** Location and magnitude payload for an exposure-sense event. */
USTRUCT(BlueprintType)
struct FExposureSenseEvent
{
	GENERATED_BODY()
	
	/** Sense class that processes this event payload. */
	using FSenseClass = class ULimenAISense_Exposure;

	/** Event magnitude; initialized to the AI invalid-range sentinel by default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sense")
	float Magnitude;

	/** World-space position associated with this exposure event. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sense")
	FVector EventLocation;
	
	/** Initializes an invalid event using the AI system's sentinel values. */
	FExposureSenseEvent() : Magnitude(FAISystem::InvalidRange), EventLocation(FAISystem::InvalidLocation) {}
	/** Initializes an event at a world location with an optional magnitude. */
	explicit FExposureSenseEvent(const FVector& InEventLocation, float InMagnitude = 0.f) : Magnitude(InMagnitude), EventLocation(InEventLocation) {}
	
	/** Returns whether the magnitude and location are finite and not sentinel values. */
	bool IsValid() const
	{
		return FMath::IsFinite(Magnitude) && !EventLocation.ContainsNaN()
			&& Magnitude != FAISystem::InvalidRange && EventLocation != FAISystem::InvalidLocation;
	}

	/** Converts to true when this event passes IsValid(). */
	explicit operator bool() const
	{
		return IsValid();
	}
};


/** AI perception sense that detects unobstructed radial directions around listeners. */
UCLASS()
class LIMENAI_API ULimenAISense_Exposure : public UAISense
{
	GENERATED_BODY()
	
public:
	/** Reports a custom exposure event to the perception system, if available and valid.
	 * @param WorldContextObject Object used to locate the active perception system.
	 * @param Location World-space location associated with the event.
	 * @param Magnitude Magnitude stored in the event payload.
	 */
	static void ReportCustomEvent(UObject* WorldContextObject, const FVector& Location, float Magnitude = 0.f);
	
	/** Creates the exposure sense. */
	ULimenAISense_Exposure();
	/** Extracts and registers an exposure payload from a wrapped sense event. */
	virtual void RegisterWrappedEvent(UAISenseEvent& PerceptionEvent) override;

	/** Queues a valid event and requests an immediate sense update. */
	void RegisterEvent(const FExposureSenseEvent& Event);
	
	
protected:
	/** Scans configured listeners and registers stimuli for exposed directions. */
	virtual float Update() override;
	
private:
	friend struct FLimenAITestAccess;
	/** Pending events queued for the next sense update. */
	TArray<FExposureSenseEvent> RegisteredEvents;
};
