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
	UPROPERTY(EditAnywhere, Category="Storage Item")
	FName DevelopmentName;
	UPROPERTY(EditAnywhere, Category="Storage Item")
	FText Category;
	UPROPERTY(EditAnywhere, Category="Storage Item")
	FText DisplayName;

	UFUNCTION(BlueprintCallable, Category="Limen|Archives")
	FName GetDevelopmentName() const;
	UFUNCTION(BlueprintCallable, Category="Limen|Archives")
	FText GetCategory() const;
	UFUNCTION(BlueprintCallable, Category="Limen|Archives")
	FText GetDisplayName() const;

	virtual bool ShouldSaveData() const override;
	virtual bool ShouldLoadData() const override;
	virtual void PreDataSaved() override;
	virtual void PostDataSaved() override;
	virtual void PreDataLoaded() override;
	virtual void PostDataLoaded() override;
	virtual FName GetUniqueDeterministicId() const override;

protected:
};
