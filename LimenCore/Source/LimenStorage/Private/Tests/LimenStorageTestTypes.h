// Copyright Face Software. All Rights Reserved.

#pragma once

#include "LimenStorageItem.h"
#include "LimenStorageSubsystem.h"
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

/** @brief Storage item that is never saved, used to verify reloads keep transient items. */
UCLASS(Transient)
class ULimenTestTransientStorageItem : public ULimenStorageItem
{
	GENERATED_BODY()

public:
	/** @brief Excludes this item from save data. */
	virtual bool ShouldSaveData() const override { return false; }
};

/** @brief Local-player storage test double that records its slot name without touching disk. */
UCLASS(Transient)
class ULimenTestLocalPlayerStorage : public ULimenLocalPlayerStorageSubsystem
{
	GENERATED_BODY()

public:
	/** @brief Keeps this test double from being created for real local players. */
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override { return false; }
	/** @brief Skips persistence so only the local-player slot naming runs. */
	virtual void InitializeStorage(ULimenSaveSubsystem* InSaveSubsystem, UObject* InContextObject) override {}
	/** @brief Returns the configured save slot name. */
	const FString& GetSaveName() const { return SaveDataName; }
	/** @brief Sets an explicit save slot name before initialization. */
	void SetSaveName(const FString& Name) { SaveDataName = Name; }
};