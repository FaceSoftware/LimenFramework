// Fill out your copyright notice in the Description page of Project Settings.


#include "BTService/LimenBTService_SetFocus.h"

#include "AIController.h"


ULimenBTService_SetFocus::ULimenBTService_SetFocus(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	FocusPriority = EAIFocusPriority::Gameplay;
	
	NodeName = "Set gameplay focus";
}
