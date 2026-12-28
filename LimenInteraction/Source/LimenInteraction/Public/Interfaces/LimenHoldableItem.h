// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LimenHoldableItem.generated.h"

/** Unreal reflection wrapper for the holdable-item marker interface. */
UINTERFACE()
class ULimenHoldableItem : public UInterface
{
	GENERATED_BODY()
};

/** Marker interface for actors that can be held by interaction systems. */
class LIMENINTERACTION_API ILimenHoldableItem
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
};
