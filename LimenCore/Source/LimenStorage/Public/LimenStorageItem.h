// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/LimenSaveObjectInterface.h"
#include "UObject/Object.h"
#include "LimenStorageItem.generated.h"

/**
 * @brief Represents an individual item within the Limen storage system.
 *
 * This class serves as a container for metadata and identification information associated with
 * a specific entry in the Limen storage layer. It provides the necessary structure to reference
 * and manage stored objects throughout their lifecycle, including retrieval, modification,
 * and deletion operations.
 */
UCLASS(Abstract, Blueprintable, BlueprintType)
class LIMENSTORAGE_API ULimenStorageItem : public UObject, public ILimenSaveObjectInterface
{
	GENERATED_BODY()

public:	
	/** @brief Development-time identifier for this storage item. */
	UPROPERTY(EditAnywhere, Category="Storage Item")
	FName DevelopmentName;
	/** @brief Category used to group this item in storage views. */
	UPROPERTY(EditAnywhere, Category="Storage Item")
	FText Category;
	/** @brief Player-facing name of this item. */
	UPROPERTY(EditAnywhere, Category="Storage Item")
	FText DisplayName;

	/** @brief Returns the development identifier. */
	UFUNCTION(BlueprintCallable, Category="Limen|Archives")
	FName GetDevelopmentName() const;
	/** @brief Returns the item's category. */
	UFUNCTION(BlueprintCallable, Category="Limen|Archives")
	FText GetCategory() const;
	/** @brief Returns the player's display name for the item. */
	UFUNCTION(BlueprintCallable, Category="Limen|Archives")
	FText GetDisplayName() const;

	/** @brief Indicates whether this item should be saved. */
	virtual bool ShouldSaveData() const override;
	/** @brief Indicates whether saved data can be loaded into this item. */
	virtual bool ShouldLoadData() const override;
	/** @brief Pre-save hook for item data. */
	virtual void PreDataSaved() override;
	/** @brief Post-save hook for item data. */
	virtual void PostDataSaved() override;
	/** @brief Pre-load hook for item data. */
	virtual void PreDataLoaded() override;
	/** @brief Post-load hook for item data. */
	virtual void PostDataLoaded() override;
	/** @brief Returns the stable identifier used to match saved item data. */
	virtual FName GetUniqueDeterministicId() const override;

protected:
};
