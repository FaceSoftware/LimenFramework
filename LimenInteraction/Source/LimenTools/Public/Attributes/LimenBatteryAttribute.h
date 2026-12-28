// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Attributes/LimenAttributeBase.h"
#include "LimenBatteryAttribute.generated.h"

/** Capacity attribute configured for a full, non-recharging battery by default. */
UCLASS()
class LIMENTOOLS_API ULimenBatteryAttribute : public ULimenAttributeBase
{
	GENERATED_BODY()

public:
	/** Initializes maximum and starting charge with automatic recharge disabled. */
	ULimenBatteryAttribute();
};
