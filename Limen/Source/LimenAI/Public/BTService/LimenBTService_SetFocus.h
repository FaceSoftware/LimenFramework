// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Services/BTService_DefaultFocus.h"
#include "LimenBTService_SetFocus.generated.h"

/** Default-focus behavior-tree service configured at gameplay focus priority. */
UCLASS()
class LIMENAI_API ULimenBTService_SetFocus : public UBTService_DefaultFocus
{
	GENERATED_BODY()
	
public:
	/** Initializes the inherited focus service and sets its node name and priority. */
	explicit ULimenBTService_SetFocus(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
};
