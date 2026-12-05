// Copyright Face Software. All Rights Reserved.

#pragma once

#include "LimenStorageItem.h"
#include "LimenStorageTestTypes.generated.h"

UCLASS(Transient)
class ULimenTestStorageItem : public ULimenStorageItem
{
	GENERATED_BODY()

public:
	UPROPERTY(SaveGame)
	int32 Value = 7;
};

UCLASS(Transient)
class ULimenTestOtherStorageItem : public ULimenStorageItem
{
	GENERATED_BODY()
};