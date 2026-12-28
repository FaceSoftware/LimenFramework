// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenWeapon.h"
#include "LimenLineTraceWeapon.generated.h"


/** Weapon variant whose fire method performs hitscan line traces. */
UCLASS(Blueprintable, BlueprintType)
class LIMENWEAPONS_API ALimenLineTraceWeapon : public ALimenWeapon
{
	GENERATED_BODY()

public:
	/** Creates a line-trace weapon. */
	explicit ALimenLineTraceWeapon(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
};
