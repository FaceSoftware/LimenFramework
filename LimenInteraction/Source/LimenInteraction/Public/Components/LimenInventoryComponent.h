// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ReplicatedInventoryData.h"
#include "Async/Async.h"
#include "Interfaces/LimenInventory.h"
#include "Items/LimenItemBase.h"
#include "LimenInventoryComponent.generated.h"

class ULimenInventoryComponent;

USTRUCT()
struct FItemRegistry
{
	GENERATED_BODY();

	FItemRegistry() = default;
	FItemRegistry(const FItemRegistry& Other) = default;
	
	UPROPERTY()
	TSoftClassPtr<AActor> ItemClass;

	UPROPERTY()
	TArray<TScriptInterface<ILimenInventoryItem>> ItemInstances;
};


UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENINTERACTION_API ULimenInventoryComponent : public UActorComponent, public ILimenInventory
{
	GENERATED_BODY()

	friend FLimenReplicatedInventoryArray;
	friend FLimenReplicatedInventoryItem;

public:
	FInventoryUpdate OnInventoryUpdated;
	FInventoryUpdate OnInventoryRefreshed;
	FInventoryItemUpdate OnItemFailedToAdd;
	FInventoryItemUpdate OnItemAdded;
	FInventoryItemUpdate OnItemRemoved;
	FInventoryItemUpdate OnItemUpdated;
	
	ULimenInventoryComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void InitializeComponent() override;
	
#pragma region ILimenInventory
	
	virtual FInventoryUpdate& GetOnInventoryUpdated() override;
	virtual FInventoryUpdate& GetOnInventoryRefreshed() override;
	virtual FInventoryItemUpdate& GetOnItemFailedToAdd() override;
	virtual FInventoryItemUpdate& GetOnItemAdded() override;
	virtual FInventoryItemUpdate& GetOnItemRemoved() override;
	virtual FInventoryItemUpdate& GetOnItemUpdated() override;
	
	virtual bool AddItem(const FItemScriptInterface& NewItem) override;
	virtual int32 AddItems(const TArray<FItemScriptInterface>& NewItems) override;
	
	virtual FItemScriptInterface GetItem(const TSubclassOf<ABaseItemClass>& Class) override;
	virtual bool GetItem(const FItemScriptInterface& Item) override;
	
	virtual TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& Class) override;
	virtual TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& ItemsClass, int32 Count) override;
	virtual int32 GetItems(const TArray<FItemScriptInterface>& Items) override;
	virtual TArray<FItemScriptInterface> GetItems() override;
	
	virtual FItemScriptInterface PeekItem(const TSubclassOf<ABaseItemClass>& ItemClass) const override;
	virtual TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemClass) const override;
	virtual TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemsClass, int32 Count) const override;
	virtual TArray<FItemScriptInterface> PeekItems() const override;
	
	virtual bool ContainsItem(const FItemScriptInterface& Item) const override;
	virtual bool CanAddItem(const FItemScriptInterface& Item) const override;
	virtual int32 CanAddItems(const TArray<FItemScriptInterface>& Items) const override;
	virtual bool IsEmpty() const override;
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
	UPROPERTY(EditDefaultsOnly, Category="Invetory", meta=(ClampMin="0", EditCondition="bLimitedSize", EditConditionHides))
	uint16 InventorySize;
	UPROPERTY(EditDefaultsOnly, Category="Invetory")
	bool bLimitedSize;
	UPROPERTY(EditDefaultsOnly, Category="Invetory", meta=(MustImplement="/Script/LimenInteraction.LimenInventoryItem"))
	TArray<TSubclassOf<AActor>> StartingItems;

	virtual void ItemAdded(const TScriptInterface<ILimenInventoryItem>& NewItem);
	virtual void ItemRemoved(const TScriptInterface<ILimenInventoryItem>& Item);

	void ReplicateAddItem(const TScriptInterface<ILimenInventoryItem>& NewItem);
	void ReplicateRemoveItem(const TScriptInterface<ILimenInventoryItem>& Item);
	
private:
	UPROPERTY(Replicated, Transient)
	uint16 CurrentInventoryLoad;
	UPROPERTY(Replicated, Transient)
	uint16 CurrentInventorySize;

	UPROPERTY(Transient)
	TArray<FItemRegistry> ItemRegistries;
	UPROPERTY(Replicated, Transient)
	FLimenReplicatedInventoryArray ReplicatedItemRegistries;
	
	void ItemAddedInternal(const TScriptInterface<ILimenInventoryItem>& NewItem);
	void ItemRemovedInternal(const TScriptInterface<ILimenInventoryItem>& Item);
	
	void AddItemToRegistry(const TScriptInterface<ILimenInventoryItem>& NewItem);
	void RemoveItemsFromRegistry(const TSubclassOf<AActor>& ItemToRemove, const int32 Count);
	void UpdateInventoryLoad();
	TArray<FItemRegistry*> FindItemRegistries(const TSubclassOf<AActor>& ItemClass);
	FItemRegistry* FindItemRegistry(const TSubclassOf<AActor>& ItemClass);
	TArray<const FItemRegistry*> FindItemRegistries(const TSubclassOf<AActor>& ItemClass) const;
	const FItemRegistry* FindItemRegistry(const TSubclassOf<AActor>& ItemClass) const;
	
	bool IsFirstOfType(const TSubclassOf<AActor>& ItemClass);
	TArray<TScriptInterface<ILimenInventoryItem>> SpawnItemInstances(const TScriptInterface<ILimenInventoryItem>& InItem) const;
	
};
