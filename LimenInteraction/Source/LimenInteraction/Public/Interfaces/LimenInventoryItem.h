// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LimenInventoryItem.generated.h"


class UMeshComponent;
class UTexture;
class FNativeGameplayTag;
struct FGameplayTagContainer;
struct FGameplayTag;
class ULimenItemAction;

// This class does not need to be modified.
UINTERFACE()
class ULimenInventoryItem : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class LIMENINTERACTION_API ILimenInventoryItem
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	virtual UTexture* GetItemImage() const = 0;
	virtual const FText& GetDisplayName() const = 0;
	virtual const FText& GetDescription() const = 0;
	virtual TArray<ULimenItemAction*> GetItemActions() const = 0;
	virtual ULimenItemAction* GetPrimaryItemAction() const = 0;
	virtual int32 GetItemQuantity() const = 0;
	virtual bool HasGameplayTag(const FGameplayTag& Test) const = 0;
	virtual bool HasGameplayTag(const FNativeGameplayTag& Test) const = 0;
	virtual UStaticMeshComponent* GetStaticMesh() const = 0;
	virtual USkeletalMeshComponent* GetSkeletalMesh() const = 0;
	virtual UMeshComponent* GetMesh() const = 0;
	virtual const FGameplayTagContainer& GetTags() const = 0;
	virtual bool IsDropped() const = 0;
	
	virtual AActor* GetActor() = 0;
	virtual void PickUp(AController* InController, APawn* InPawn) = 0;
	virtual void Drop(AController* InController, APawn* InPawn) = 0;
	
	template<typename T>
	T* GetActor()
	{
		static_assert(TIsDerivedFrom<T, AActor>::Value);
		return Cast<T>(GetActor());
	}
	template<typename T>
	T* GetMesh() const
	{
		static_assert(TIsDerivedFrom<T, UMeshComponent>::Value);
		return Cast<T>(GetMesh());
	}
	template<typename T>
	T* GetItemImage() const
	{
		static_assert(TIsDerivedFrom<T, UTexture>::Value);
		return Cast<T>(GetItemImage());
	}
};
