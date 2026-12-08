// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LimenAsyncInitializer.generated.h"

// This class does not need to be modified.
/**
 * @brief Interface for objects that perform asynchronous initialization work.
 * The level transition system polls implementers to know when it is safe to finish a loading screen.
 */
UINTERFACE()
class ULimenAsyncInitializer : public UInterface
{
	GENERATED_BODY()
};

/**
 * @brief Native interface declaring the async initialization query.
 * Implementers must provide IsWorking_Implementation and return true while their work is still in progress.
 */
class LIMENLEVELTRANSITIONS_API ILimenAsyncInitializer
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	/**
	 * @brief Queries whether asynchronous initialization work is still in progress.
	 * @return True if the object is still working, false if it is done.
	 */
	UFUNCTION(BlueprintNativeEvent, Category="Limen|Level Transitions")
	bool IsWorking() const;
	/** @brief Native implementation hook; pure virtual so implementers must provide their own check. */
	virtual bool IsWorking_Implementation() const = 0;
};
