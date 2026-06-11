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


USTRUCT(BlueprintType)
struct FGridInventoryCell
{
	GENERATED_BODY()
public:
	static FGridInventoryCell MakeParent();
	static FGridInventoryCell MakeParent(const FGridItemDefinition& Definition, const TScriptInterface<ILimenInventoryItem>& InItem, const bool bItemRotated);
	static FGridInventoryCell MakeParent(const FGridItemDefinition& Definition, const TArray<TScriptInterface<ILimenInventoryItem>>& InItems, const bool bItemRotated);
	static FGridInventoryCell MakeChild(FGridInventoryCell* Parent);
	
	FGridInventoryCell();
	bool IsParent() const;
	bool IsOccupied() const;
	FGridInventoryCell* GetParent() const;
	const TArray<FGridInventoryCell*>& GetChildren() const;
	TScriptInterface<ILimenInventoryItem> GetItem();
	bool GetItem(const TScriptInterface<ILimenInventoryItem>& Instance);
	TArray<TScriptInterface<ILimenInventoryItem>> GetItems();
	const TArray<TScriptInterface<ILimenInventoryItem>>& PeekItems() const;
	TSubclassOf<AActor> GetItemClass() const;
	void AddChild(FGridInventoryCell* Child);
	const FGridItemDefinition* GetDefinition() const;
	void AddItem(const TScriptInterface<ILimenInventoryItem>& Item);
	FIntVector2 GetItemSize() const;
	bool IsItemRotated() const;

private:
	FGridInventoryCell* ParentCell;
	TArray<FGridInventoryCell*> ChildCells;
	TArray<TScriptInterface<ILimenInventoryItem>> Items;
	FGridItemDefinition GridItemDefinition;
	bool bItemRotated;
};

struct FLimenReplicatedGridInventoryArray;

USTRUCT()
struct FLimenReplicatedGridInventoryItem : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY()	
	TSoftClassPtr<AActor> ItemClass;
	UPROPERTY()
	TWeakObjectPtr<AActor> ItemInstance;
	UPROPERTY()
	FGridInventoryCell InventoryCellData;
	UPROPERTY()
	FIntVector2 Coordinates = FIntVector2(0.f);
	UPROPERTY()
	bool bRotated;

	explicit FLimenReplicatedGridInventoryItem(AActor* InItem, const FIntVector2& InCoordinates, bool bInRotated);
	FLimenReplicatedGridInventoryItem();

	void PreReplicatedRemove(const FLimenReplicatedGridInventoryArray& InArraySerializer);
	void PostReplicatedAdd(const FLimenReplicatedGridInventoryArray& InArraySerializer);
	void PostReplicatedChange(const FLimenReplicatedGridInventoryArray& InArraySerializer);
	FString GetDebugString();
};

class ULimenGridInventoryComponent;

USTRUCT()
struct FLimenReplicatedGridInventoryArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FLimenReplicatedGridInventoryItem> Items;
	UPROPERTY()
	TWeakObjectPtr<ULimenGridInventoryComponent> OwnerInventory;

	bool NetDeltaSerialize(FNetDeltaSerializeInfo & DeltaParms);
	
	void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize);
	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);
	void PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize);
};

DECLARE_STRUCT_OPS_TYPE_TRAITS(FLimenReplicatedGridInventoryArray)

struct FInventoryCellUpdate
{
	FInventoryCellUpdate() = default;
	FInventoryCellUpdate(const FIntVector2& InCoord, const FGridInventoryCell* InCell, bool bInRotated = false);
	
	FIntVector2 ItemRootCoordinate;
	bool bRotated;
	const FGridInventoryCell* ParentCell;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FGridInventoryUpdate, const TArray<FInventoryCellUpdate>& /* Updated Cells */)

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENINTERACTION_API ULimenGridInventoryComponent : public UActorComponent, public ILimenInventory
{
	GENERATED_BODY()

public:
	using FInventoryCell = FGridInventoryCell;
	
	FInventoryUpdate OnInventoryUpdated;
	FInventoryUpdate OnInventoryRefreshed;
	FInventoryItemUpdate OnItemFailedToAdd;
	FInventoryItemUpdate OnItemAdded;
	FInventoryItemUpdate OnItemRemoved;
	FInventoryItemUpdate OnItemUpdated;
	
	ULimenGridInventoryComponent();
	virtual void InitializeComponent() override;
	virtual void UninitializeComponent() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
#pragma region ILimenInventory
	
	virtual FInventoryUpdate& GetOnInventoryUpdated() override;
	virtual FInventoryUpdate& GetOnInventoryRefreshed() override;
	virtual FInventoryItemUpdate& GetOnItemFailedToAdd() override;
	virtual FInventoryItemUpdate& GetOnItemAdded() override;
	virtual FInventoryItemUpdate& GetOnItemRemoved() override;
	virtual FInventoryItemUpdate& GetOnItemUpdated() override;
	
	virtual bool AddItem(const FItemScriptInterface& Item) override;
	virtual int32 AddItems(const TArray<FItemScriptInterface>& NewItems) override;
	
	virtual FItemScriptInterface GetItem(const TSubclassOf<ABaseItemClass>& Class) override;
	virtual bool GetItem(const FItemScriptInterface& Item) override;
	
	virtual TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& Class) override;
	virtual TArray<FItemScriptInterface> GetItems(const TSubclassOf<ABaseItemClass>& ItemsClass, int32 Count) override;
	virtual int32 GetItems(const TArray<FItemScriptInterface>& Items) override;
	virtual TArray<FItemScriptInterface> GetItems() override;
	
	virtual FItemScriptInterface PeekItem(const TSubclassOf<ABaseItemClass>& ItemClass) const override;
	virtual TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemClass) const override;
	virtual TArray<FItemScriptInterface> PeekItems(const TSubclassOf<ABaseItemClass>& ItemClass, int32 Count) const override;
	virtual TArray<FItemScriptInterface> PeekItems() const override;
	
	virtual bool ContainsItem(const FItemScriptInterface& Item) const override;
	virtual bool CanAddItem(const FItemScriptInterface& Item) const override;
	virtual int32 CanAddItems(const TArray<FItemScriptInterface>& Items) const override;
	virtual bool IsEmpty() const override;
	virtual bool IsFull() const override;

#pragma endregion
	
#pragma region BaseMethods
	
	bool AddItem(const FItemScriptInterface& Item, const FIntVector2& Coordinates, const bool bRotate);
	FItemScriptInterface GetItem(const FIntVector2& Coordinates);
	TArray<FItemScriptInterface> PeekItems(const FIntVector2& Coordinates) const;
	
#pragma endregion
	
#pragma region BaseMethodsVariants

	void AddItemChecked(const FItemScriptInterface& Item);
	void AddItems(TArray<FItemScriptInterface>& Items, const FIntVector2& Coordinates, const bool bRotate);
	TArray<FItemScriptInterface> GetItemStack(const FIntVector2& Coordinates);

#pragma endregion
	
	bool MoveItem(const FItemScriptInterface& Item, const FIntVector2& NewCoordinates, const bool bRotate);
	int32 MoveItemStack(const FIntVector2& From, const FIntVector2& To, const bool bRotate);
	
	bool CanAddItem(const FItemScriptInterface& Item, FIntVector2& OutCoordinates, bool& bOutRotate) const;
	bool CanAddItemAt(const FItemScriptInterface& Item, const FIntVector2& Coordinates, const bool bRotate) const;
	int32 CanAddStackAt(const TArray<FItemScriptInterface>& Items, const FIntVector2& Coordinates, const bool bRotate) const;
	bool CanMoveItemTo(const FItemScriptInterface& Item, const FIntVector2& Coordinates, const bool bRotate) const;
	int32 CanMoveStackTo(const TArray<FItemScriptInterface>& Items, const FIntVector2& Coordinates, const bool bRotate) const;
	
	FIntVector2 GetItemCoordinates(const FItemScriptInterface& Item) const;
	FIntVector2 GetSize() const;
	ULimenGridItemDatabase* GetItemDatabase() const;
	const FInventoryCell* GetCell(const FIntVector2& Coordinates) const;
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inventory")
	TObjectPtr<ULimenGridItemDatabase> ItemDatabase;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inventory")
	FIntVector2 Size;
	
	void ReplicateAddItem(const FItemScriptInterface& Item, const FIntVector2& Coordinates, bool bRotated);
	void ReplicateRemoveItem(const FItemScriptInterface& Item, const FIntVector2& Coordinates);
	void ReplicateMoveItem(const FItemScriptInterface& Item, const FIntVector2& NewCoordinates, bool bRotated);
	
private:
	TArray<FInventoryCell> Cells;
	UPROPERTY(Replicated, Transient) FLimenReplicatedGridInventoryArray ReplicatedItems;
	
	int32 CoordinateToIndex(const FIntVector2& Coordinate) const;
	FIntVector2 IndexToCoordinate(const int32 Index) const;
	bool IsLocationValid(const FIntVector2& Location) const;
	bool IsRegionValid(const FIntVector2& Origin, const FIntVector2& Extent) const;
	bool IsIndexValid(int32 Index) const;
	

	void ItemAddedInternal(const FItemScriptInterface& Item, const FInventoryCellUpdate& Cell);
	void ItemRemovedInternal(const FItemScriptInterface& Item, const FInventoryCellUpdate& Cell);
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
