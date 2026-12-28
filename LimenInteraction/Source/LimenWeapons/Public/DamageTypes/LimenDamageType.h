// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LimenDamageType.generated.h"

class UActorComponent;


/** Inputs describing one damage application, including its impact context. */
USTRUCT(BlueprintType)
struct FDamageParameters
{
	GENERATED_BODY()

	/** Constructs default damage parameters. */
	FDamageParameters() = default;

	UPROPERTY(BlueprintReadOnly)
	float DamageValue = 0; ///< Raw damage value before damage-type processing.
	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<UPrimitiveComponent> HitComponent; ///< Component struck by the damage, when applicable.
	UPROPERTY(BlueprintReadOnly)
	FName HitBoneName; ///< Name of the struck bone, or None when no bone was hit.
	UPROPERTY(BlueprintReadOnly)
	FRotator DamageDirection = FRotator::ZeroRotator; ///< Direction of incoming damage in world space.
};

/** Base policy for calculating a damage tick and deciding whether application ends. */
UCLASS()
class LIMENWEAPONS_API ULimenDamageType : public UObject
{
	GENERATED_BODY()

public:
	/** Creates a damage type with default behavior. */
	ULimenDamageType();

	/** Calculates damage for one elapsed interval; the base implementation returns the raw value. */
	virtual float ProcessRawDamage(const float DeltaSeconds, const FDamageParameters& DamageParams);
	/** Returns whether this type should stop applying after the current damage tick. */
	virtual bool ShouldStopApplyingDamage() const;

protected:

private:
};
