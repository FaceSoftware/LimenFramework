// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "ReplicatedInventoryData.h"
#include "Components/ActorComponent.h"
#include "DataAssets/LimenGridItemDatabase.h"
#include "Interfaces/LimenInventory.h"
#include "Items/LimenItemBase.h"
#include "LimenGridInventoryComponent.generated.h"

class ULimenGridItemDatabase;


/** Cell representing an item root, stack, or child within an item footprint. */
USTRUCT(BlueprintType)
struct FGridInventoryCell
{
	GENERATED_BODY()
public:
	/** Creates an empty parent cell. */
	static FGridInventoryCell MakeParent();
	/** Creates a parent cell containing one item and its grid definition. */
	static FGridInventoryCell MakeParent(const FGridItemDefinition& Definition, const TScriptInterface<ILimenInventoryItem>& InItem, const bool bItemRotated);
	/** Creates a parent cell containing a stack of items and its grid definition. */
	static FGridInventoryCell MakeParent(const FGridItemDefinition& Definition, const TArray<TScriptInterface<ILimenInventoryItem>>& InItems, const bool bItemRotated);
	/** Creates a child cell referring to the supplied parent. */
	static FGridInventoryCell MakeChild(FGridInventoryCell* Parent);
	
	/** Initializes an unoccupied cell with no parent. */
	FGridInventoryCell();
	/** Returns whether this cell is the root cell for an item footprint. */
	bool IsParent() const;
	/** Returns whether this cell belongs to an occupied item footprint. */
	bool IsOccupied() const;
	/** Returns the root cell for this footprint, or null when this is a root. */
	FGridInventoryCell* GetParent() const;
	/** Returns cells covered by this item's footprint. */
	const TArray<FGridInventoryCell*>& GetChildren() const;
	/** Removes and returns one item from this cell's stack. */
	TScriptInterface<ILimenInventoryItem> GetItem();
	/** Removes the specified item instance from this cell's stack. */
	bool GetItem(const TScriptInterface<ILimenInventoryItem>& Instance);
	/** Removes and returns all items in this cell's stack. */
	TArray<TScriptInterface<ILimenInventoryItem>> GetItems();
	/** Returns the stack without removing any items. */
	const TArray<TScriptInterface<ILimenInventoryItem>>& PeekItems() const;
	/** Returns the actor class represented by this cell's definition. */
	TSubclassOf<AActor> GetItemClass() const;
	/** Adds a child cell to this parent footprint. */
	void AddChild(FGridInventoryCell* Child);
	/** Returns the item definition assigned to this parent cell, or null for a child. */
	const FGridItemDefinition* GetDefinition() const;
	/** Adds an item instance to this cell's stack. */
	void AddItem(const TScriptInterface<ILimenInventoryItem>& Item);
	/** Returns the item's occupied dimensions after applying its rotation. */
	FIntVector2 GetItemSize() const;
	/** Returns whether the item footprint is rotated. */
	bool IsItemRotated() const;

private:
	/** Parent cell when this cell is part of another item's footprint. */
	FGridInventoryCell* ParentCell;
	/** Cells covered by this item's footprint, excluding this cell. */
	TArray<FGridInventoryCell*> ChildCells;
	/** Item instances stored in this cell's stack. */
	TArray<TScriptInterface<ILimenInventoryItem>> Items;
	/** Definition controlling this item's footprint and stacking rules. */
	FGridItemDefinition GridItemDefinition;
	/** Whether the item footprint is rotated. */
	bool bItemRotated;
};

struct FLimenReplicatedGridInventoryArray;

USTRUCT()
struct FLimenReplicatedGridInventoryItem : public FFastArraySerializerItem
{
	GENERATED_BODY()

	/** Class of the replicated item. */
	UPROPERTY()
	TSoftClassPtr<AActor> ItemClass;
	/** Runtime actor instance represented by this entry. */
	UPROPERTY()
	TWeakObjectPtr<AActor> ItemInstance;
	/** Grid cell data replicated with the item entry. */
	UPROPERTY()
	FGridInventoryCell InventoryCellData;
	/** Root coordinate of the item in the inventory grid. */
	UPROPERTY()
	FIntVector2 Coordinates = FIntVector2(0.f);
	/** Whether the item is rotated within the grid. */
	UPROPERTY()
	bool bRotated;
	/** Locally applied actor instance; transient and not sent over the network. */
	UPROPERTY(NotReplicated, Transient)
	TObjectPtr<AActor> AppliedItem;

	/** Creates a replicated item entry at the supplied grid location. */
	explicit FLimenReplicatedGridInventoryItem(AActor* InItem, const FIntVector2& InCoordinates, bool bInRotated);
	/** Creates an empty replicated item entry. */
	FLimenReplicatedGridInventoryItem();

	/** Handles this item being removed from the replicated array. */
	void PreReplicatedRemove(const FLimenReplicatedGridInventoryArray& InArraySerializer);
	/** Handles this item being added to the replicated array. */
	void PostReplicatedAdd(const FLimenReplicatedGridInventoryArray& InArraySerializer);
	/** Handles this item changing in the replicated array. */
	void PostReplicatedChange(const FLimenReplicatedGridInventoryArray& InArraySerializer);
	/** Returns a diagnostic representation of this entry. */
	FString GetDebugString();
};

class ULimenGridInventoryComponent;

USTRUCT()
struct FLimenReplicatedGridInventoryArray : public FFastArraySerializer
{
	GENERATED_BODY()

	/** Replicated grid inventory entries. */
	UPROPERTY()
	TArray<FLimenReplicatedGridInventoryItem> Items;
	/** Inventory component that owns this replicated array. */
	UPROPERTY()
	TWeakObjectPtr<ULimenGridInventoryComponent> OwnerInventory;

	/** Serializes only changed entries in this fast array. */
	bool NetDeltaSerialize(FNetDeltaSerializeInfo & DeltaParms);
	
	/** Applies removals to the owning inventory after item callbacks run. */
	void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize);
	/** Applies additions to the owning inventory after item callbacks run. */
	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);
	/** Applies changes to the owning inventory after item callbacks run. */
	void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);
	/** Reconciles local item placement with the replicated entries after a receive pass. */
	void PostReplicatedReceive(const FFastArraySerializer::FPostReplicatedReceiveParameters& Parameters);
};

DECLARE_STRUCT_OPS_TYPE_TRAITS(FLimenReplicatedGridInventoryArray)

/** Describes the affected root cell and rotation for an inventory layout update. */
struct FInventoryCellUpdate
{
	/** Initializes an empty cell update. */
	FInventoryCellUpdate() = default;
	/** Describes an item's new root coordinate, cell, and rotation state. */
	FInventoryCellUpdate(const FIntVector2& InCoord, const FGridInventoryCell* InCell, bool bInRotated = false);
	
	/** Root coordinate of the affected item. */
	FIntVector2 ItemRootCoordinate;
	/** Whether the affected item is rotated. */
	bool bRotated;
	/** Parent cell containing the affected item. */
	const FGridInventoryCell* ParentCell;
};

/** Broadcast carrying the cells affected by a grid inventory layout update. */
DECLARE_MULTICAST_DELEGATE_OneParam(FGridInventoryUpdate, const TArray<FInventoryCellUpdate>& /* Updated Cells */)

/** Replicated inventory component that places item footprints in a two-dimensional grid. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENINTERACTION_API ULimenGridInventoryComponent : public UActorComponent, public ILimenInventory
{
	GENERATED_BODY()

	friend FLimenReplicatedGridInventoryArray;

public:
	/** Cell representation used by this inventory's grid. */
	using FInventoryCell = FGridInventoryCell;
	
	/** Broadcast when the inventory's item layout changes. */
	FInventoryUpdate OnInventoryUpdated;
	/** Broadcast after the inventory has been refreshed from replicated state. */
	FInventoryUpdate OnInventoryRefreshed;
	/** Broadcast when an item cannot be added. */
	FInventoryItemUpdate OnItemFailedToAdd;
	/** Broadcast when an item is added. */
	FInventoryItemUpdate OnItemAdded;
	/** Broadcast when an item is removed. */
	FInventoryItemUpdate OnItemRemoved;
	/** Broadcast when an item changes location or contents. */
	FInventoryItemUpdate OnItemUpdated;
	
	/** Creates a grid inventory component. */
	ULimenGridInventoryComponent();
	/** Initializes grid cells and replication ownership. */
	virtual void InitializeComponent() override;
	/** Releases grid and replication resources. */
	virtual void UninitializeComponent() override;
	/** Registers properties replicated by this inventory. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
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
	
	/** Adds an item if its footprint fits in the grid. */
	virtual bool AddItem(const FItemScriptInterface& Item) override;
	/** Adds as many supplied items as can fit in the grid. */
	virtual int32 AddItems(const TArray<FItemScriptInterface>& NewItems) override;
	
	/** Removes and returns an item of the requested class. */
	virtual FItemScriptInterface GetItem(const TSubclassOf<ABaseItemClass>& Class) override;
	/** Removes the specified item instance if present. */
	virtual bool GetItem(const FItemScriptInterface& Item) override;
	
	/** Removes and returns all items of the requested class. */
	virtual TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& Class) override;
	/** Removes and returns up to Count items of the requested class. */
	virtual TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& ItemsClass, int32 Count) override;
	/** Removes the supplied instances and returns the number removed. */
	virtual int32 GetItems(const TArray<FItemScriptInterface>& Items) override;
	/** Removes and returns all items from the grid. */
	virtual TArray<FItemScriptInterface> GetItems() override;
	
	/** Returns an item of the requested class without removing it. */
	virtual FItemScriptInterface PeekItem(const TSubclassOf<ABaseItemClass>& ItemClass) const override;
	/** Returns all items of the requested class without removing them. */
	virtual TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemClass) const override;
	/** Returns up to Count items of the requested class without removing them. */
	virtual TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemClass, int32 Count) const override;
	/** Returns all items without removing them. */
	virtual TArray<FItemScriptInterface> PeekItems() const override;
	
	/** Tests whether the specified item instance is in the grid. */
	virtual bool ContainsItem(const FItemScriptInterface& Item) const override;
	/** Tests whether the item can fit in the grid. */
	virtual bool CanAddItem(const FItemScriptInterface& Item) const override;
	/** Returns how many supplied items can fit in the grid. */
	virtual int32 CanAddItems(const TArray<FItemScriptInterface>& Items) const override;
	/** Returns whether the grid contains no items. */
	virtual bool IsEmpty() const override;
	/** Returns whether the grid has no available placement for another item. */
	virtual bool IsFull() const override;

#pragma endregion
	
#pragma region BaseMethods
	
	/** Places an item at the requested coordinate and rotation when the space is valid. */
	bool AddItem(const FItemScriptInterface& Item, const FIntVector2& Coordinates, const bool bRotate);
	/** Removes and returns the item rooted at the specified coordinate. */
	FItemScriptInterface GetItem(const FIntVector2& Coordinates);
	/** Returns the item stack rooted at a coordinate without removing it. */
	TArray<FItemScriptInterface> PeekItems(const FIntVector2& Coordinates) const;
	
#pragma endregion
	
#pragma region BaseMethodsVariants

	/** Adds an item at the first valid location, asserting if placement is impossible. */
	void AddItemChecked(const FItemScriptInterface& Item);
	/** Adds items beginning at the requested coordinate, respecting rotation. */
	void AddItems(TArray<FItemScriptInterface>& Items, const FIntVector2& Coordinates, const bool bRotate);
	/** Removes and returns the stack rooted at the specified coordinate. */
	TArray<FItemScriptInterface> GetItemStack(const FIntVector2& Coordinates);

#pragma endregion
	
	/** Moves an item to a new root coordinate and rotation if its footprint fits. */
	bool MoveItem(const FItemScriptInterface& Item, const FIntVector2& NewCoordinates, const bool bRotate);
	/** Moves as many items as possible from one stack location to another. */
	int32 MoveItemStack(const FIntVector2& From, const FIntVector2& To, const bool bRotate);
	
	/** Finds a valid coordinate and rotation for an item without changing the inventory. */
	bool CanAddItem(const FItemScriptInterface& Item, FIntVector2& OutCoordinates, bool& bOutRotate) const;
	/** Tests whether the item footprint fits at the requested coordinate and rotation. */
	bool CanAddItemAt(const FItemScriptInterface& Item, const FIntVector2& Coordinates, const bool bRotate) const;
	/** Returns the number of items from a stack that fit at the requested location. */
	int32 CanAddStackAt(const TArray<FItemScriptInterface>& Items, const FIntVector2& Coordinates, const bool bRotate) const;
	/** Tests whether an existing item can be moved to the requested location. */
	bool CanMoveItemTo(const FItemScriptInterface& Item, const FIntVector2& Coordinates, const bool bRotate) const;
	/** Returns how many items from a stack can be moved to the requested location. */
	int32 CanMoveStackTo(const TArray<FItemScriptInterface>& Items, const FIntVector2& Coordinates, const bool bRotate) const;
	
	/** Returns the root coordinate occupied by the specified item. */
	FIntVector2 GetItemCoordinates(const FItemScriptInterface& Item) const;
	/** Returns the grid dimensions in cells. */
	FIntVector2 GetSize() const;
	/** Returns the data asset defining item footprints and stacking rules. */
	ULimenGridItemDatabase* GetItemDatabase() const;
	/** Returns the cell at a coordinate, or null when the coordinate is invalid. */
	const FInventoryCell* GetCell(const FIntVector2& Coordinates) const;
	
protected:
	/** Item definition database used to determine footprint and stack limits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inventory")
	TObjectPtr<ULimenGridItemDatabase> ItemDatabase;
	/** Number of columns and rows in the grid. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inventory")
	FIntVector2 Size;
	
	/** Replicates an item addition at the specified grid location. */
	void ReplicateAddItem(const FItemScriptInterface& Item, const FIntVector2& Coordinates, bool bRotated);
	/** Replicates removal of an item at the specified grid location. */
	void ReplicateRemoveItem(const FItemScriptInterface& Item, const FIntVector2& Coordinates);
	/** Replicates an item's new grid location and rotation. */
	void ReplicateMoveItem(const FItemScriptInterface& Item, const FIntVector2& NewCoordinates, bool bRotated);
	
private:
	/** Grid cells storing item roots and their covered footprints. */
	TArray<FInventoryCell> Cells;
	/** Fast-array entries carrying grid item state to clients. */
	UPROPERTY(Replicated, Transient) FLimenReplicatedGridInventoryArray ReplicatedItems;
	
	/** Converts a grid coordinate to its linear cell-array index. */
	int32 CoordinateToIndex(const FIntVector2& Coordinate) const;
	/** Converts a linear cell-array index to its grid coordinate. */
	FIntVector2 IndexToCoordinate(const int32 Index) const;
	/** Tests whether a coordinate lies within the grid dimensions. */
	bool IsLocationValid(const FIntVector2& Location) const;
	/** Tests whether a rectangular region lies within the grid dimensions. */
	bool IsRegionValid(const FIntVector2& Origin, const FIntVector2& Extent) const;
	/** Tests whether a linear cell-array index is valid. */
	bool IsIndexValid(int32 Index) const;
	/** Returns how many of the supplied items can move together to the requested location. */
	int32 CountMovableItems(const TArray<FItemScriptInterface>& Items, const FIntVector2& Coordinates, const bool bRotate) const;
	

	/** Applies local inventory notifications after an item is added. */
	void ItemAddedInternal(const FItemScriptInterface& Item, const FInventoryCellUpdate& Cell);
	/** Applies local inventory notifications after an item is removed. */
	void ItemRemovedInternal(const FItemScriptInterface& Item, const FInventoryCellUpdate& Cell);
	/** Applies local inventory notifications after an item moves. */
	void ItemMovedInternal(const FItemScriptInterface& Item, const FInventoryCellUpdate& Previous, const FInventoryCellUpdate& New);
	
	/**
	 * @brief Base item addition functionality without side effects
	 */
	bool AddItemInternal(const FItemScriptInterface& Item, const FIntVector2& Coordinates, FInventoryCell*& OutParentCell, const bool bRotate);
	/**
	 * @brief Base item removal functionality without side effects
	 */
	FItemScriptInterface GetItemInternal(const FItemScriptInterface& Item, const FIntVector2& Coordinates, FInventoryCell*& OutParentCell);
};
