// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LimenAISense_Exposure.h"
#include "Perception/AISenseEvent.h"
#include "LimenAISenseEvent_Exposure.generated.h"


/** UAISenseEvent wrapper for a single exposure stimulus. */
UCLASS()
class LIMENAI_API ULimenAISenseEvent_Exposure : public UAISenseEvent
{
	GENERATED_BODY()
	
public:
	/** Returns the identifier of ULimenAISense_Exposure. */
	virtual FAISenseID GetSenseID() const override;

	/** Returns the exposure payload carried by this event. */
	const FExposureSenseEvent& GetExposureEvent() const
	{
		return Event;
	}
	
protected:
	/** Exposure location and magnitude delivered to the custom sense. */
	UPROPERTY(EditAnywhere, Category = "Sense")
	FExposureSenseEvent Event;
};
