// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ReplicatedInventoryData.h"
#include "Async/Async.h"
#include "Interfaces/LimenInventory.h"
#include "Items/LimenItemBase.h"
#include "LimenInventoryComponent.generated.h"

class ULimenInventoryComponent;

/** Registry grouping inventory item instances by their actor class. */
USTRUCT()
struct FItemRegistry
{
	GENERATED_BODY();

	/** Creates an empty item registry. */
	FItemRegistry() = default;
	/** Copies an existing item registry. */
	FItemRegistry(const FItemRegistry& Other) = default;
	/** Class used to group the registered item instances. */
	UPROPERTY()
	TSoftClassPtr<AActor> ItemClass;
	/** Instances currently registered for this item class. */
	UPROPERTY()
	TArray<TScriptInterface<ILimenInventoryItem>> ItemInstances;
};


/** Replicated inventory component that groups and manages item actor instances. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENINTERACTION_API ULimenInventoryComponent : public UActorComponent, public ILimenInventory
{
	GENERATED_BODY()

	friend FLimenReplicatedInventoryArray;
	friend FLimenReplicatedInventoryItem;

public:
	/** Broadcast when inventory contents change. */
	FInventoryUpdate OnInventoryUpdated;
	/** Broadcast after the inventory has been refreshed. */
	FInventoryUpdate OnInventoryRefreshed;
	/** Broadcast when an item cannot be added. */
	FInventoryItemUpdate OnItemFailedToAdd;
	/** Broadcast when an item is added. */
	FInventoryItemUpdate OnItemAdded;
	/** Broadcast when an item is removed. */
	FInventoryItemUpdate OnItemRemoved;
	/** Broadcast when an item is updated. */
	FInventoryItemUpdate OnItemUpdated;
	
	/** Creates an inventory component. */
	ULimenInventoryComponent();
	/** Registers replicated inventory state. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** Loads configured starting items and initializes inventory state. */
	virtual void InitializeComponent() override;
	
#pragma region ILimenInventory
	
	/** Returns the inventory-content-changed delegate. */
	virtual FInventoryUpdate& GetOnInventoryUpdated() override;
	/** Returns the inventory-refreshed delegate. */
	virtual FInventoryUpdate& GetOnInventoryRefreshed() override;
	/** Returns the failed-to-add delegate. */
	virtual FInventoryItemUpdate& GetOnItemFailedToAdd() override;
	/** Returns the item-added delegate. */
	virtual FInventoryItemUpdate& GetOnItemAdded() override;
	/** Returns the item-removed delegate. */
	virtual FInventoryItemUpdate& GetOnItemRemoved() override;
	/** Returns the item-updated delegate. */
	virtual FInventoryItemUpdate& GetOnItemUpdated() override;
	
	/** Adds one item instance to the inventory. */
	virtual bool AddItem(const FItemScriptInterface& NewItem) override;
	/** Adds as many supplied item instances as the inventory permits. */
	virtual int32 AddItems(const TArray<FItemScriptInterface>& NewItems) override;
	
	/** Removes and returns an item of the requested class. */
	virtual FItemScriptInterface GetItem(const TSubclassOf<ABaseItemClass>& Class) override;
	/** Removes the specified item instance if it is present. */
	virtual bool GetItem(const FItemScriptInterface& Item) override;
	
	/** Removes and returns all items of the requested class. */
	virtual TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& Class) override;
	/** Removes and returns up to Count items of the requested class. */
	virtual TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& ItemsClass, int32 Count) override;
	/** Removes the supplied item instances and returns the number removed. */
	virtual int32 GetItems(const TArray<FItemScriptInterface>& Items) override;
	/** Removes and returns every item in the inventory. */
	virtual TArray<FItemScriptInterface> GetItems() override;
	
	/** Returns an item of the requested class without removing it. */
	virtual FItemScriptInterface PeekItem(const TSubclassOf<ABaseItemClass>& ItemClass) const override;
	/** Returns all items of the requested class without removing them. */
	virtual TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemClass) const override;
	/** Returns up to Count items of the requested class without removing them. */
	virtual TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemsClass, int32 Count) const override;
	/** Returns all items without removing them. */
	virtual TArray<FItemScriptInterface> PeekItems() const override;
	
	/** Tests whether the specified item instance is in the inventory. */
	virtual bool ContainsItem(const FItemScriptInterface& Item) const override;
	/** Tests whether the specified item can be added. */
	virtual bool CanAddItem(const FItemScriptInterface& Item) const override;
	/** Returns the number of supplied items that can be added. */
	virtual int32 CanAddItems(const TArray<FItemScriptInterface>& Items) const override;
	/** Returns whether the inventory contains no items. */
	virtual bool IsEmpty() const override;
	/** Returns whether the inventory has reached its capacity. */
	virtual bool IsFull() const override;
	
#pragma endregion

	/**
	 * @brief Loads the specified inventory items into the component.
	 * @param NewInventoryToLoad A list of item classes to load into the inventory.
	 * @return An array of item instances that have been successfully loaded.
	 */
	TArray<TScriptInterface<ILimenInventoryItem>> LoadInventory(const TArray<TSubclassOf<AActor>>& NewInventoryToLoad);
	/**
	 * @brief Saves the current inventory by collecting all item instances present in the component's registries.
	 * @return An array of item instances currently stored in the inventory.
	 */
	TArray<TScriptInterface<ILimenInventoryItem>> SaveInventory() const;

	/**
	 * @brief Checks if the inventory has the capacity to accommodate additional space.
	 * @param ExtraDesiredSpace The additional space required in the inventory.
	 * @return True if the inventory can accommodate the additional space, false otherwise.
	 */
	bool HasCapacity(const int32 ExtraDesiredSpace) const;

protected:
	/** Maximum item count when limited capacity is enabled. */
	UPROPERTY(EditDefaultsOnly, Category="Invetory", meta=(ClampMin="0", EditCondition="bLimitedSize", EditConditionHides))
	uint16 InventorySize;
	/** Whether this inventory enforces a maximum item count. */
	UPROPERTY(EditDefaultsOnly, Category="Invetory")
	bool bLimitedSize;
	/** Item actor classes spawned into the inventory at initialization. */
	UPROPERTY(EditDefaultsOnly, Category="Invetory", meta=(MustImplement="/Script/LimenInteraction.LimenInventoryItem"))
	TArray<TSubclassOf<AActor>> StartingItems;

	/** Handles inventory-specific behavior after an item is added. */
	virtual void ItemAdded(const TScriptInterface<ILimenInventoryItem>& NewItem);
	/** Handles inventory-specific behavior after an item is removed. */
	virtual void ItemRemoved(const TScriptInterface<ILimenInventoryItem>& Item);

	/** Replicates an item addition to clients. */
	void ReplicateAddItem(const TScriptInterface<ILimenInventoryItem>& NewItem);
	/** Replicates an item removal to clients. */
	void ReplicateRemoveItem(const TScriptInterface<ILimenInventoryItem>& Item);
	
private:
	/** Number of items currently stored. */
	UPROPERTY(Replicated, Transient)
	uint16 CurrentInventoryLoad;
	/** Capacity currently available to this inventory. */
	UPROPERTY(Replicated, Transient)
	uint16 CurrentInventorySize;

	/** Local item registries grouped by item class. */
	UPROPERTY(Transient)
	TArray<FItemRegistry> ItemRegistries;
	/** Fast-array representation of replicated item registries. */
	UPROPERTY(Replicated, Transient)
	FLimenReplicatedInventoryArray ReplicatedItemRegistries;
	
	/** Updates local state and dispatches notifications after an item is added. */
	void ItemAddedInternal(const TScriptInterface<ILimenInventoryItem>& NewItem);
	/** Updates local state and dispatches notifications after an item is removed. */
	void ItemRemovedInternal(const TScriptInterface<ILimenInventoryItem>& Item);
	
	/** Adds an item instance to its class registry. */
	void AddItemToRegistry(const TScriptInterface<ILimenInventoryItem>& NewItem);
	/** Removes up to Count registered instances of the specified class. */
	void RemoveItemsFromRegistry(const TSubclassOf<AActor>& ItemToRemove, const int32 Count);
	/** Recalculates the current inventory load from registered items. */
	void UpdateInventoryLoad();
	/** Finds all local registries matching an item class. */
	TArray<FItemRegistry*> FindItemRegistries(const TSubclassOf<AActor>& ItemClass);
	/** Finds the mutable local registry matching an item class. */
	FItemRegistry* FindItemRegistry(const TSubclassOf<AActor>& ItemClass);
	/** Finds all matching registries through a const inventory view. */
	TArray<const FItemRegistry*> FindItemRegistries(const TSubclassOf<AActor>& ItemClass) const;
	/** Finds a matching registry through a const inventory view. */
	const FItemRegistry* FindItemRegistry(const TSubclassOf<AActor>& ItemClass) const;
	
	/** Tests whether the specified class is the first registered item of its type. */
	bool IsFirstOfType(const TSubclassOf<AActor>& ItemClass);
	/** Spawns actor instances corresponding to the supplied inventory item. */
	TArray<TScriptInterface<ILimenInventoryItem>> SpawnItemInstances(const TScriptInterface<ILimenInventoryItem>& InItem) const;
	
};
