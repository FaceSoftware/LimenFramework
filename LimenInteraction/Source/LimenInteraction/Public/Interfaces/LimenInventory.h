// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LimenInventory.generated.h"

class ULimenInventoryItem;
class ILimenInventory;
class ILimenInventoryItem;

/** Unreal reflection wrapper for the inventory interface. */
UINTERFACE()
class ULimenInventory : public UInterface
{
	GENERATED_BODY()
};



/** Inventory event carrying the item whose state changed. */
DECLARE_MULTICAST_DELEGATE_OneParam(FInventoryItemUpdate, const TScriptInterface<ILimenInventoryItem>& /* Item */);
/** Inventory event carrying the inventory that changed. */
DECLARE_MULTICAST_DELEGATE_OneParam(FInventoryUpdate, const TScriptInterface<ILimenInventory>& /* Inventory */);

/** Contract for inventories that add, remove, query, and replicate item instances. */
class LIMENINTERACTION_API ILimenInventory
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	/** Interface type alias for inventory items. */
	using IItemInterface = ILimenInventoryItem;
	/** UObject interface type corresponding to the inventory item interface. */
	using UItemInterface = ULimenInventoryItem;
	/** Script interface wrapper used for inventory item references. */
	using FItemScriptInterface = TScriptInterface<IItemInterface>;
	/** Base actor type used by inventory item class arguments. */
	using ABaseItemClass = AActor;
	
	/** Returns the delegate broadcast after any inventory content change. */
	virtual FInventoryUpdate& GetOnInventoryUpdated() = 0;
	/** Returns the delegate broadcast after a full inventory refresh. */
	virtual FInventoryUpdate& GetOnInventoryRefreshed() = 0;
	/** Returns the delegate broadcast when adding an item fails. */
	virtual FInventoryItemUpdate& GetOnItemFailedToAdd() = 0;
	/** Returns the delegate broadcast when an item is added. */
	virtual FInventoryItemUpdate& GetOnItemAdded() = 0;
	/** Returns the delegate broadcast when an item is removed. */
	virtual FInventoryItemUpdate& GetOnItemRemoved() = 0;
	/** Returns the delegate broadcast when an item is updated. */
	virtual FInventoryItemUpdate& GetOnItemUpdated() = 0;
	
	/**
	 * @brief Adds a new item to the inventory.
	 * @param NewItem The item to add to the inventory.
	 * @return True if the item was successfully added, false otherwise.
	 */
	virtual bool AddItem(const FItemScriptInterface& NewItem) = 0;
	/**
	 * @brief Adds a list of new item to the inventory.
	 * @param NewItems The list of items to add.
	 * @return The number of items that were added.
	 */
	virtual int32 AddItems(const TArray<FItemScriptInterface>& NewItems) = 0;
	/**
	 * @brief Removes an item of a specified class from the inventory.
	 * @param ItemClass The class of the item to remove.
	 * @return The removed item instance.
	 */
	virtual FItemScriptInterface GetItem(const TSubclassOf<ABaseItemClass>& ItemClass) = 0;
	/**
	 * @brief Removes a specific item instance from the inventory.
	 * @param Item The item instance to remove.
	 * @return True if the item was removed, false if the item could not be removed.
	 */
	virtual bool GetItem(const FItemScriptInterface& Item) = 0;
	/**
	 * @brief Removes an item of the specified type from the inventory.
	 * @tparam T The class of the item to retrieve.
	 * @return A pointer to the item instance of the specified type. Returns nullptr if the item is not found.
	 */
	template <typename T> T* GetItem()
	{
		static_assert(TIsDerivedFrom<T, ABaseItemClass>::Value);
		return Cast<T>(GetItem(TSubclassOf<ABaseItemClass>(T::StaticClass())).GetObject());
	}
	/**
	 * @brief Removes all the items from a specific class from the inventory.
	 * @param ItemsClass The class of the items to retrieve.
	 * @return A list of the removed item instances.
	 */
	virtual TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& ItemsClass) = 0;
	/**
	 * @brief Removes items from a specific class from the inventory.
	 * @param ItemsClass The class of the items to retrieve.
	 * @param Count The number of items to retrieve.
	 * @return A list of the removed item instances.
	 */
	virtual TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& ItemsClass, int32 Count) = 0;
	/**
	* @brief Removes specific item instances from the inventory.
	 * @param Items The instances to remove.
	 * @return The number of removed instances.
	 */
	virtual int32 GetItems(const TArray<FItemScriptInterface>& Items) = 0;
	/**
	 * @brief Removes all the items in the inventory.
	 * @return A list with all the items in the inventory.
	 */
	virtual TArray<FItemScriptInterface> GetItems() = 0;
	/**
	 * @brief Removes all the items of a class from the inventory.
	 * @tparam T The item's class.
	 * @return A list with all the items in the inventory.
	 */
	template <typename T>
	TArray<T*> GetItems()
	{
		static_assert(TIsDerivedFrom<T, ABaseItemClass>::Value);
		TArray<FItemScriptInterface> Items = GetItems(TSubclassOf<ABaseItemClass>(T::StaticClass()));
		TArray<T*> Result;
		for (const FItemScriptInterface& Item : Items)
		{
			if (T* Actor = Cast<T>(Item.GetObject()))
			{
				Result.Push(Actor);
			}
		}
		return Result;
	}
	
	/** Returns an item of the requested class without removing it. */
	virtual FItemScriptInterface PeekItem(const TSubclassOf<ABaseItemClass>& ItemClass) const = 0;
	/** Returns an item of the requested class cast to a type, without removing it. */
	template <typename T>
	T* PeekItem() const
	{
		static_assert(TIsDerivedFrom<T, ABaseItemClass>::Value);
		return Cast<T>(PeekItem(T::StaticClass()).GetObject());
	}
	
	/** Returns all items of the requested class without removing them. */
	virtual TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemClass) const = 0;
	/** Returns up to the requested count of items of a class without removing them. */
	virtual TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemClass, int32 Count) const = 0;
	/**
	 * @brief Retrieves all the items in the inventory.
	 * @return A list with all the items in the inventory.
	 */
	virtual TArray<FItemScriptInterface> PeekItems() const = 0;
	/** Returns all items of a class cast to a type without removing them. */
	template <typename T>
	TArray<T*> PeekItems() const
	{
		static_assert(TIsDerivedFrom<T, ABaseItemClass>::Value);
		TArray<FItemScriptInterface> Items = PeekItems(T::StaticClass());
		TArray<T*> Result;
		for (const FItemScriptInterface& Item : Items)
		{
			if (T* Actor = Cast<T>(Item.GetObject()))
			{
				Result.Push(Actor);
			}
		}
		return Result;
	}
	
	/** Returns whether this inventory contains the specified item instance. */
	virtual bool ContainsItem(const FItemScriptInterface& Item) const = 0;
	/** Tests whether the item can currently be added. */
	virtual bool CanAddItem(const FItemScriptInterface& Item) const = 0;
	/** Returns how many supplied items can currently be added. */
	virtual int32 CanAddItems(const TArray<FItemScriptInterface>& Items) const = 0;
	/** Returns whether the inventory contains no items. */
	virtual bool IsEmpty() const = 0;
	/** Returns whether the inventory has reached its capacity. */
	virtual bool IsFull() const = 0;
};
