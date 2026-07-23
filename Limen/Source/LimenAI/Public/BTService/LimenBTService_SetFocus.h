// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Services/BTService_DefaultFocus.h"
#include "LimenBTService_SetFocus.generated.h"

/**
 * 
 */
UCLASS()
class LIMENAI_API ULimenBTService_SetFocus : public UBTService_DefaultFocus
{
	GENERATED_BODY()
	
public:
	explicit ULimenBTService_SetFocus(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
};
