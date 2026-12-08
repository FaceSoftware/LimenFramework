// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenInventoryItem.h"
#include "UObject/Interface.h"
#include "LimenSlotInventoryItem.generated.h"

// This class does not need to be modified.
/** Unreal reflection wrapper for the slot-compatible inventory item interface. */
UINTERFACE()
class ULimenSlotInventoryItem : public UInterface
{
	GENERATED_BODY()
};

/** Interface for inventory items that declare which named slots can contain them. */
class LIMENINTERACTION_API ILimenSlotInventoryItem
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	/** Returns the names of slots that accept this item. */
	virtual TArray<FName> CompatibleSlots() const = 0;
	/** Returns the preferred slot name for this item. */
	virtual FName DefaultSlot() const = 0;
};
