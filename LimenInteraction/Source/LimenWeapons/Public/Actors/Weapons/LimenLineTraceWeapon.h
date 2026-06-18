// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenWeapon.h"
#include "LimenLineTraceWeapon.generated.h"


UCLASS(Blueprintable, BlueprintType)
class LIMENWEAPONS_API ALimenLineTraceWeapon : public ALimenWeapon
{
	GENERATED_BODY()

public:
	explicit ALimenLineTraceWeapon(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
};
