// Fill out your copyright notice in the Description page of Project Settings.


#include "AISenses/LimenAISenseEvent_Exposure.h"


FAISenseID ULimenAISenseEvent_Exposure::GetSenseID() const
{
	// return Super::GetSenseID();
	return UAISense::GetSenseID<ULimenAISense_Exposure>();
}
