// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LimenAttackAbilityInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(NotBlueprintable)
class LIMENABILITYSYSTEM_API ULimenAttackAbilityInterface : public UInterface
{
	GENERATED_BODY()
};

/** Contract for attack abilities that expose damage and effective range. */
class LIMENABILITYSYSTEM_API ILimenAttackAbilityInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	/** Returns the damage value provided by the implementing attack ability. */
	UFUNCTION(BlueprintCallable, Category="Limen|Abilities")
	virtual float GetAbilityDamage() const = 0;
	/** Returns the effective range provided by the implementing attack ability. */
	UFUNCTION(BlueprintCallable, Category="Limen|Abilities")
	virtual float GetAbilityRange() const = 0;
};
