// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Items/LimenItemBase.h"
#include "LimenBattery.generated.h"

class ULimenBatteryAttribute;
class ULimenAttributeComponent;

/** Inventory item representing a drainable battery. */
UCLASS()
class LIMENTOOLS_API ALimenBattery : public ALimenItemBase
{
	GENERATED_BODY()

public:	
	/** Creates the battery and its capacity attribute. */
	ALimenBattery();
	/** Initializes battery capacity after construction. */
	virtual void OnConstruction(const FTransform& Transform) override;
	/** Begins play for the battery actor. */
	virtual void BeginPlay() override;
	/** Carries the battery charge through SaveGame archives. */
	virtual void Serialize(FArchive& Ar) override;

	/** Indicates whether battery data should be loaded. */
	virtual bool ShouldLoadData() const override;
	/** Indicates whether battery data should be saved. */
	virtual bool ShouldSaveData() const override;
	
	/** Returns whether the battery has no remaining charge. */
	bool IsEmpty() const;
	/** Returns remaining charge as a fraction of maximum capacity in percent. */
	float GetPercentage() const;
	/** Removes the absolute value of the requested amount from the charge. */
	void Drain(const float Value);

	/** Returns the attribute that stores this battery's charge. */
	ULimenBatteryAttribute* GetBatteryCapacity() const;
	
private:
	/** Attribute tracking the battery's current and maximum charge. */
	UPROPERTY()
	TObjectPtr<ULimenBatteryAttribute> Capacity;

	/** Charge in transit to or from a SaveGame archive; negative when there is none. */
	UPROPERTY(SaveGame)
	float SavedCharge;
};
