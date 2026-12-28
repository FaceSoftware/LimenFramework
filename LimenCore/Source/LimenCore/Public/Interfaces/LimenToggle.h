// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LimenToggle.generated.h"

class AController;
// This class does not need to be modified.
/** @brief Unreal reflection type for the LimenToggle Blueprint interface. */
UINTERFACE(BlueprintType, Blueprintable)
class LIMENCORE_API ULimenToggle : public UInterface
{
	GENERATED_BODY()
};

/**
 * @brief Interface for objects that can be turned on and off, such as traps or interactive devices.
 */
class LIMENCORE_API ILimenToggle
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:

	/**
	 * @brief Turns the object on; implement in Blueprint or C++ derived classes.
	 * @param Controller Controller responsible for activating the object, if any.
	 * @param Instigator Pawn that triggered the activation, if any.
	 */
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	void TurnOn(AController* Controller, APawn* Instigator);
	
	/**
	 * @brief Turns the object off; implement in Blueprint or C++ derived classes.
	 * @param Controller Controller responsible for deactivating the object, if any.
	 * @param Instigator Pawn that triggered the deactivation, if any.
	 */
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
	void TurnOff(AController* Controller, APawn* Instigator);
};
