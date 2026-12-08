// Copyright Face Software. All Rights Reserved.

#pragma once

#include "LimenStorageItem.h"
#include "LimenStorageTestTypes.generated.h"

/** @brief Storage item test double with a serializable integer value. */
UCLASS(Transient)
class ULimenTestStorageItem : public ULimenStorageItem
{
	GENERATED_BODY()

public:
	/** @brief Value persisted by storage serialization tests. */
	UPROPERTY(SaveGame)
	int32 Value = 7;
};

/** @brief Second storage item type used to verify class-specific lookups. */
UCLASS(Transient)
class ULimenTestOtherStorageItem : public ULimenStorageItem
{
	GENERATED_BODY()
};