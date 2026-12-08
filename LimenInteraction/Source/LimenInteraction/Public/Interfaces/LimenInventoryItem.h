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

/** Unreal reflection wrapper for the inventory-item interface. */
UINTERFACE()
class ULimenInventoryItem : public UInterface
{
	GENERATED_BODY()
};

/** Contract exposing inventory metadata, tags, meshes, and pickup/drop behavior for an item actor. */
class LIMENINTERACTION_API ILimenInventoryItem
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	/** Returns the item's image texture. */
	virtual UTexture* GetItemImage() const = 0;
	/** Returns the item's display name. */
	virtual const FText& GetDisplayName() const = 0;
	/** Returns the item's descriptive text. */
	virtual const FText& GetDescription() const = 0;
	/** Returns the actions available for this item. */
	virtual TArray<ULimenItemAction*> GetItemActions() const = 0;
	/** Returns the number of item instances represented by this item. */
	virtual int32 GetItemQuantity() const = 0;
	/** Returns whether the item has the specified gameplay tag. */
	virtual bool HasGameplayTag(const FGameplayTag& Test) const = 0;
	/** Returns whether the item has the specified native gameplay tag. */
	virtual bool HasGameplayTag(const FNativeGameplayTag& Test) const = 0;
	/** Returns the item's static mesh component, if any. */
	virtual UStaticMeshComponent* GetStaticMesh() const = 0;
	/** Returns the item's skeletal mesh component, if any. */
	virtual USkeletalMeshComponent* GetSkeletalMesh() const = 0;
	/** Returns the item's mesh component, if any. */
	virtual UMeshComponent* GetMesh() const = 0;
	/** Returns all gameplay tags assigned to the item. */
	virtual const FGameplayTagContainer& GetTags() const = 0;
	/** Returns whether the item is currently dropped in the world. */
	virtual bool IsDropped() const = 0;
	
	/** Returns the actor implementing this interface. */
	virtual AActor* GetActor() = 0;
	/** Picks up the item for the supplied controller and pawn. */
	virtual void PickUp(AController* InController, APawn* InPawn) = 0;
	/** Drops the item for the supplied controller and pawn. */
	virtual void Drop(AController* InController, APawn* InPawn) = 0;
	
	/** Returns the implementing actor cast to a type, or null on mismatch. */
	template<typename T>
	T* GetActor()
	{
		static_assert(TIsDerivedFrom<T, AActor>::Value);
		return Cast<T>(GetActor());
	}
	/** Returns the item's mesh cast to a component type, or null on mismatch. */
	template<typename T>
	T* GetMesh() const
	{
		static_assert(TIsDerivedFrom<T, UMeshComponent>::Value);
		return Cast<T>(GetMesh());
	}
	/** Returns the item's image cast to a texture type, or null on mismatch. */
	template<typename T>
	T* GetItemImage() const
	{
		static_assert(TIsDerivedFrom<T, UTexture>::Value);
		return Cast<T>(GetItemImage());
	}
};
