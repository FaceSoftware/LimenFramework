// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LimenAISense_Exposure.h"
#include "Perception/AISenseEvent.h"
#include "LimenAISenseEvent_Exposure.generated.h"


/**
 * 
 */
UCLASS()
class LIMENAI_API ULimenAISenseEvent_Exposure : public UAISenseEvent
{
	GENERATED_BODY()
	
public:	
	virtual FAISenseID GetSenseID() const override;

	const FExposureSenseEvent& GetExposureEvent() const
	{
		return Event;
	}
	
protected:
	UPROPERTY(EditAnywhere, Category = "Sense")
	FExposureSenseEvent Event;
};
