// Copyright Face Software. All Rights Reserved.


#include "Actors/Weapons/LimenLineTraceWeapon.h"

#include "FireMethods/LimenWeaponFireMethod.h"


ALimenLineTraceWeapon::ALimenLineTraceWeapon(const FObjectInitializer& InObjectInitializer) : Super(InObjectInitializer)
{
	FireMethodClass = ULimenLineTraceFireMethod::StaticClass();
}
