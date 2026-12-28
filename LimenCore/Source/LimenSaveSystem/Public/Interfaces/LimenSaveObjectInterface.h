// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LimenSaveObjectInterface.generated.h"

class ULimenSaveData;
/** @brief Unreal reflection wrapper for the save-object interface. */
UINTERFACE()
class LIMENSAVESYSTEM_API ULimenSaveObjectInterface : public UInterface
{
	GENERATED_BODY()
};

/** @brief Contract implemented by objects that participate in save and load operations. */
class LIMENSAVESYSTEM_API ILimenSaveObjectInterface
{
	GENERATED_BODY()

public:
	/**
	 * @brief Checks if this object's data should be saved.
	 * @return True if it can, false otherwise.
	 */
	virtual bool ShouldSaveData() const = 0;
	/**
	 * @brief Checks if this object can be used for loading data.
	 * @return True if it can, false otherwise.
	 */
	virtual bool ShouldLoadData() const = 0;
	/**
	 * @brief Called immediately before the object's data is serialized for saving.
	 */
	virtual void PreDataSaved() = 0;
	/**
	 * @brief Called after the object's data has been serialized for saving.
	 */
	virtual void PostDataSaved() = 0;
	/**
	 * @brief Called immediately before saved data is applied to the object.
	 */
	virtual void PreDataLoaded() = 0;
	/**
	 * @brief Called after saved data has been applied to the object.
	 */
	virtual void PostDataLoaded() = 0;
	/**
	 * @brief Returns a stable identifier used to match this object to saved data.
	 * @return The object's deterministic save identifier.
	 */
	virtual FName GetUniqueDeterministicId() const = 0;
};
