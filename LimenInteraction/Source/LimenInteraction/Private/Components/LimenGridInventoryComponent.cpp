// Copyright FaceSoftware. All rights reserved.


#include "Components/LimenGridInventoryComponent.h"

#include "BlueprintLibraries/LimenMath.h"
#include "DataAssets/LimenGridItemDatabase.h"
#include "LogMacros/LimenInteractionLogMacros.h"
#include "LogMacros/LimenLogMacros.h"
#include "Net/UnrealNetwork.h"


FGridInventoryCell FGridInventoryCell::MakeParent()
{
	return FGridInventoryCell();
}

FGridInventoryCell FGridInventoryCell::MakeParent(const FGridItemDefinition& Definition,
                                                  const TScriptInterface<ILimenInventoryItem>& InItem,
                                                  const bool bItemRotated)
{
	FGridInventoryCell Out;
	Out.Items.Push(InItem);
	Out.GridItemDefinition = Definition;
	Out.bItemRotated = bItemRotated;
	return Out;
}

FGridInventoryCell FGridInventoryCell::MakeParent(const FGridItemDefinition& Definition,
                                                  const TArray<TScriptInterface<ILimenInventoryItem>>& InItems,
                                                  const bool bItemRotated)
{
#if !UE_BUILD_SHIPPING || USE_CHECKS_IN_SHIPPING
	// Validate that all items on the cell are of the same class
	const UClass* Class = nullptr;
	for (const TScriptInterface<ILimenInventoryItem>& Item : InItems)
	{
		if (UNLIKELY(!Class)) { Class = Item->GetActor()->GetClass(); }
		check(LIKELY(Class == Item->GetActor()->GetClass()))
	}
#endif

	FGridInventoryCell Out;
	Out.Items.Append(InItems);
	Out.GridItemDefinition = Definition;
	Out.bItemRotated = bItemRotated;
	return Out;
}

FGridInventoryCell FGridInventoryCell::MakeChild(FGridInventoryCell* Parent)
{
	check(Parent)
	check(Parent->IsParent())

	FGridInventoryCell Out;
	Out.ParentCell = Parent;
	return Out;
}

FGridInventoryCell::FGridInventoryCell() : ParentCell(nullptr), bItemRotated(false)
{
}

bool FGridInventoryCell::IsParent() const
{
	return ParentCell == nullptr;
}

bool FGridInventoryCell::IsOccupied() const
{
	if (ParentCell) { return ParentCell->IsOccupied(); }
	return !Items.IsEmpty();
}

FGridInventoryCell* FGridInventoryCell::GetParent() const
{
	return ParentCell;
}

const TArray<FGridInventoryCell*>& FGridInventoryCell::GetChildren() const
{
	if (ParentCell) { return ParentCell->GetChildren(); }
	return ChildCells;
}

TScriptInterface<ILimenInventoryItem> FGridInventoryCell::GetItem()
{
	if (ParentCell) { return ParentCell->GetItem(); }
	return Items.Pop();
}

bool FGridInventoryCell::GetItem(const TScriptInterface<ILimenInventoryItem>& Instance)
{
	if (Instance == nullptr) { return GetItem() != nullptr; }
	
	if (ParentCell) { return ParentCell->GetItem(Instance); }
	const int32 RemovedItems = Items.Remove(Instance);
	check(RemovedItems == 0 || RemovedItems == 1)
	return RemovedItems == 1;
}

TArray<TScriptInterface<ILimenInventoryItem>> FGridInventoryCell::GetItems()
{
	if (ParentCell) { return ParentCell->GetItems(); }

	auto ItemsTemp = MoveTemp(Items);
	check(Items.IsEmpty())
	return ItemsTemp;
}

const TArray<TScriptInterface<ILimenInventoryItem>>& FGridInventoryCell::PeekItems() const
{
	if (!ParentCell) { return Items; }
	return ParentCell->PeekItems();
}

TSubclassOf<AActor> FGridInventoryCell::GetItemClass() const
{
	if (ParentCell) { return ParentCell->GetItemClass(); }
	return GridItemDefinition.Class;
}

void FGridInventoryCell::AddChild(FGridInventoryCell* Child)
{
	if (ParentCell)
	{
		ParentCell->AddChild(Child);
		return;
	}
	ChildCells.Push(Child);
}

const FGridItemDefinition* FGridInventoryCell::GetDefinition() const
{
	if (ParentCell) { return ParentCell->GetDefinition(); }
	return &GridItemDefinition;
}

void FGridInventoryCell::AddItem(const TScriptInterface<ILimenInventoryItem>& Item)
{
	if (ParentCell)
	{
		ParentCell->AddItem(Item);
		return;
	}

	check(Item)
	check(Item->GetActor()->GetClass() == GridItemDefinition.Class)
	Items.Push(Item);
}

FIntVector2 FGridInventoryCell::GetItemSize() const
{
	if (ParentCell) { return ParentCell->GetItemSize(); }
	return bItemRotated ? Limen::Math::SwizzleIntVector2(GridItemDefinition.Size) : GridItemDefinition.Size;
}

bool FGridInventoryCell::IsItemRotated() const
{
	if (ParentCell) { return ParentCell->IsItemRotated(); }
	return bItemRotated;
}


///
///
///



FLimenReplicatedGridInventoryItem::FLimenReplicatedGridInventoryItem(AActor* InItem, const FIntVector2& InCoordinates,
	const bool bInRotated)
{
	check(InItem != nullptr);

	ItemClass = InItem->GetClass();
	ItemInstance = InItem;
	Coordinates = InCoordinates;
	bRotated = bInRotated;
}

FLimenReplicatedGridInventoryItem::FLimenReplicatedGridInventoryItem() : bRotated(false)
{
}

void FLimenReplicatedGridInventoryItem::PreReplicatedRemove(const FLimenReplicatedGridInventoryArray& InArraySerializer)
{
	ULimenGridInventoryComponent* Inventory = InArraySerializer.OwnerInventory.Get();
	if (Inventory && Inventory->GetOwner() && !Inventory->GetOwner()->HasAuthority() && AppliedItem)
	{
		Inventory->GetItem(TScriptInterface<ILimenInventoryItem>(AppliedItem.Get()));
	}
	AppliedItem = nullptr;
}

void FLimenReplicatedGridInventoryItem::PostReplicatedAdd(const FLimenReplicatedGridInventoryArray& InArraySerializer)
{
	ULimenGridInventoryComponent* Inventory = InArraySerializer.OwnerInventory.Get();
	if (!Inventory || !Inventory->GetOwner() || Inventory->GetOwner()->HasAuthority() || !ItemInstance.IsValid()) { return; }
	if (AppliedItem == ItemInstance.Get()) { return; }
	PreReplicatedRemove(InArraySerializer);
	const TScriptInterface<ILimenInventoryItem> Item(ItemInstance.Get());
	if (!Item) { return; }
	// A failed add leaves AppliedItem empty so that a later receive retries it.
	if (!Inventory->ContainsItem(Item) && !Inventory->AddItem(Item, Coordinates, bRotated)) { return; }
	AppliedItem = ItemInstance.Get();
}

void FLimenReplicatedGridInventoryItem::PostReplicatedChange(
	const FLimenReplicatedGridInventoryArray& InArraySerializer)
{
	PostReplicatedAdd(InArraySerializer);
}

FString FLimenReplicatedGridInventoryItem::GetDebugString()
{
	return ItemInstance.IsValid() ? ItemInstance->GetName() : TEXT("Invalid Item");
}


///
///
///


bool FLimenReplicatedGridInventoryArray::NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms)
{
	return FastArrayDeltaSerialize<FLimenReplicatedGridInventoryItem, FLimenReplicatedGridInventoryArray>(
		Items, DeltaParms, *this);
}

void FLimenReplicatedGridInventoryArray::PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize)
{
}

void FLimenReplicatedGridInventoryArray::PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize)
{
}

void FLimenReplicatedGridInventoryArray::PostReplicatedChange(const TArrayView<int32>& ChangedIndices, int32 FinalSize)
{
}

void FLimenReplicatedGridInventoryArray::PostReplicatedReceive(const FFastArraySerializer::FPostReplicatedReceiveParameters& Parameters)
{
	ULimenGridInventoryComponent* Inventory = OwnerInventory.Get();
	if (!Inventory || !Inventory->GetOwner() || Inventory->GetOwner()->HasAuthority()) { return; }

	struct FPendingMove
	{
		FLimenReplicatedGridInventoryItem* Entry;
		TScriptInterface<ILimenInventoryItem> Item;
		FInventoryCellUpdate Previous;
		const FGridInventoryCell* NewCell = nullptr;
	};
	TArray<FPendingMove> Moves;

	// Remove every misplaced item before adding any of them back, so that swaps do not collide.
	for (FLimenReplicatedGridInventoryItem& Entry : Items)
	{
		if (!Entry.ItemInstance.IsValid()) { continue; }
		const TScriptInterface<ILimenInventoryItem> Item(Entry.ItemInstance.Get());
		if (!Item || !Inventory->ContainsItem(Item)) { continue; }

		const FIntVector2 RootCoordinates = Inventory->GetItemCoordinates(Item);
		const bool bLocalRotated = Inventory->GetCell(RootCoordinates)->IsItemRotated();
		if (RootCoordinates == Entry.Coordinates && bLocalRotated == Entry.bRotated) { continue; }

		FGridInventoryCell* OldCell = nullptr;
		if (!Inventory->GetItemInternal(Item, RootCoordinates, OldCell)) { continue; }
		Moves.Add({&Entry, Item, FInventoryCellUpdate(RootCoordinates, OldCell, bLocalRotated)});
	}

	for (FPendingMove& Move : Moves)
	{
		FGridInventoryCell* NewCell = nullptr;
		if (Inventory->AddItemInternal(Move.Item, Move.Entry->Coordinates, NewCell, Move.Entry->bRotated))
		{
			Move.NewCell = NewCell;
		}
	}

	// Notify only once the grid is in its final layout.
	for (const FPendingMove& Move : Moves)
	{
		if (Move.NewCell)
		{
			Inventory->ItemMovedInternal(Move.Item, Move.Previous,
				FInventoryCellUpdate(Move.Entry->Coordinates, Move.NewCell, Move.Entry->bRotated));
		}
		else
		{
			Move.Entry->AppliedItem = nullptr;
			Inventory->ItemRemovedInternal(Move.Item, Move.Previous);
		}
	}

	// Apply entries that could not be added while other items still occupied their cells.
	for (FLimenReplicatedGridInventoryItem& Entry : Items) { Entry.PostReplicatedAdd(*this); }
}



///
///
///



FInventoryCellUpdate::FInventoryCellUpdate(const FIntVector2& InCoord, const FGridInventoryCell* InCell, const bool bInRotated)
	: ItemRootCoordinate(InCoord), bRotated(bInRotated), ParentCell(InCell)
{
}

ULimenGridInventoryComponent::ULimenGridInventoryComponent()
{
	SetIsReplicatedByDefault(true);
	SetIsReplicated(true);
	bWantsInitializeComponent = true;
}

void ULimenGridInventoryComponent::InitializeComponent()
{
	Super::InitializeComponent();
	ReplicatedItems.OwnerInventory = this;
	Cells.AddDefaulted(Size.X * Size.Y);
}

void ULimenGridInventoryComponent::UninitializeComponent()
{
	Super::UninitializeComponent();
	Cells.Empty();
}

void ULimenGridInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ReplicatedItems,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
}

FInventoryUpdate& ULimenGridInventoryComponent::GetOnInventoryUpdated()
{
	return OnInventoryUpdated;
}

FInventoryUpdate& ULimenGridInventoryComponent::GetOnInventoryRefreshed()
{
	return OnInventoryRefreshed;
}

FInventoryItemUpdate& ULimenGridInventoryComponent::GetOnItemFailedToAdd()
{
	return OnItemFailedToAdd;
}

FInventoryItemUpdate& ULimenGridInventoryComponent::GetOnItemAdded()
{
	return OnItemAdded;
}

FInventoryItemUpdate& ULimenGridInventoryComponent::GetOnItemRemoved()
{
	return OnItemRemoved;
}

FInventoryItemUpdate& ULimenGridInventoryComponent::GetOnItemUpdated()
{
	return OnItemUpdated;
}

bool ULimenGridInventoryComponent::AddItem(const FItemScriptInterface& Item)
{
	FIntVector2 Coordinates;
	bool bRotate;
	
	if (CanAddItem(Item, Coordinates, bRotate))
	{
		verify(AddItem(Item, Coordinates, bRotate))
		return true;
	}
	return false;
}

int32 ULimenGridInventoryComponent::AddItems(const TArray<FItemScriptInterface>& NewItems)
{
	int32 ItemsAdded = 0;
	FIntVector2 Coordinates;
	bool bRotate;
	
	for (auto& ItemInterface : NewItems)
	{
		if (CanAddItem(ItemInterface, Coordinates, bRotate))
		{
			verify(AddItem(ItemInterface, Coordinates, bRotate))
			ItemsAdded++;
		}
	}

	return ItemsAdded;
}

ULimenGridInventoryComponent::FItemScriptInterface ULimenGridInventoryComponent::GetItem(
	const TSubclassOf<ABaseItemClass>& Class)
{
	const FItemScriptInterface Item = PeekItem(Class);
	FItemScriptInterface Out = Item ? GetItem(GetItemCoordinates(Item)) : FItemScriptInterface();
	return Out;
}

bool ULimenGridInventoryComponent::GetItem(const FItemScriptInterface& Item)
{
	if (!ContainsItem(Item)) { return false; }

	const FIntVector2 RootCoordinates = GetItemCoordinates(Item);
	FInventoryCell* ParentCell;
	if (!GetItemInternal(Item, RootCoordinates, ParentCell)) { return false; }
	ItemRemovedInternal(Item, FInventoryCellUpdate(RootCoordinates, ParentCell));
	return true;
}

TArray<ULimenGridInventoryComponent::FItemScriptInterface> ULimenGridInventoryComponent::GetItems(
	const TSubclassOf<ABaseItemClass>& Class)
{
	TArray<FItemScriptInterface> Result;
	while (true)
	{
		if (FItemScriptInterface Item = GetItem(Class); LIKELY(Item))
		{
			Result.Push(Item);
			continue;
		}
		break;
	}
	return Result;
}

TArray<ILimenInventory::FItemScriptInterface> ULimenGridInventoryComponent::GetItems(
	const TSubclassOf<ABaseItemClass>& ItemsClass, const int32 Count)
{
	TArray<FItemScriptInterface> Result;
	for (int i = 0; i < Count; ++i)
	{
		if (const FItemScriptInterface Item = GetItem(ItemsClass); LIKELY(Item.GetObject()))
		{
			Result.Push(Item);
			continue;
		}
		break;
	}
	return Result;
}

int32 ULimenGridInventoryComponent::GetItems(const TArray<FItemScriptInterface>& Items)
{
	int32 TotalRemoved = 0;
	for (const FItemScriptInterface& Item : Items)
	{
		TotalRemoved += static_cast<int32>(GetItem(Item));
	}
	return TotalRemoved;
}

TArray<ILimenInventory::FItemScriptInterface> ULimenGridInventoryComponent::GetItems()
{
	TArray<FItemScriptInterface> Result;
	while (true)
	{
		TSubclassOf<ABaseItemClass> ItemClass = ABaseItemClass::StaticClass();
		if (FItemScriptInterface Item = GetItem(ItemClass); LIKELY(Item))
		{
			Result.Push(Item);
			continue;
		}
		break;
	}
	return Result;
}

ULimenGridInventoryComponent::FItemScriptInterface ULimenGridInventoryComponent::PeekItem(
	const TSubclassOf<ABaseItemClass>& ItemClass) const
{
	TSet<FItemScriptInterface> Out;
	for (int X = 0; X < Size.X; ++X)
		for (int Y = 0; Y < Size.Y; ++Y)
		{
			TArray Items = PeekItems(FIntVector2(X, Y));
			if (Items.IsEmpty()) { continue; }

			if (Items[0] && Items[0]->GetActor()->IsA(ItemClass))
			{
				return FItemScriptInterface(Items[0]);
			}
		}

	return FItemScriptInterface();
}

TArray<ULimenGridInventoryComponent::FItemScriptInterface> ULimenGridInventoryComponent::PeekItems(
	const TSubclassOf<ABaseItemClass>& ItemClass) const
{
	// Make this a set so we don't add items that span multiple cells twice.
	TSet<FItemScriptInterface> Out;
	for (int X = 0; X < Size.X; ++X)
		for (int Y = 0; Y < Size.Y; ++Y)
		{
			TArray Items = PeekItems(FIntVector2(X, Y));
			if (Items.IsEmpty()) { continue; }

			if (Items[0] && Items[0]->GetActor()->IsA(ItemClass))
			{
				Out.Append(Items);
			}
		}

	return Out.Array();
}

TArray<ILimenInventory::FItemScriptInterface> ULimenGridInventoryComponent::PeekItems(
	const TSubclassOf<ABaseItemClass>& ItemClass, int32 Count) const
{
	if (Count <= 0) { return TArray<FItemScriptInterface>(); }
	
	// Make this a set so we don't add items that span multiple cells twice.
	TSet<FItemScriptInterface> Out;
	for (int X = 0; X < Size.X; ++X)
		for (int Y = 0; Y < Size.Y; ++Y)
		{
			TArray Items = PeekItems(FIntVector2(X, Y));
			if (Items.IsEmpty()) { continue; }

			if (Items[0] && Items[0]->GetActor()->IsA(ItemClass))
			{
				for (const FItemScriptInterface& Item : Items)
				{
					Out.Add(Item);
					if (Out.Num() >= Count) { return Out.Array(); }
				}
			}
		}

	return Out.Array();
}

TArray<ILimenInventory::FItemScriptInterface> ULimenGridInventoryComponent::PeekItems() const
{
	return PeekItems(TSubclassOf<ABaseItemClass>(ABaseItemClass::StaticClass()));
}

bool ULimenGridInventoryComponent::ContainsItem(const FItemScriptInterface& Item) const
{
	for (const FInventoryCell& Cell : Cells)
	{
		if (Cell.PeekItems().Contains(Item))
		{
			return true;
		}
	}
	return false;
}

bool ULimenGridInventoryComponent::CanAddItem(const FItemScriptInterface& Item) const
{
	FIntVector2 DummyCoordinates;
	bool bDummyRotate;
	return CanAddItem(Item, DummyCoordinates, bDummyRotate);
}

int32 ULimenGridInventoryComponent::CanAddItems(const TArray<FItemScriptInterface>& Items) const
{
	int32 TotalItemsThatCanBeAdded = 0;
	for (auto& ItemInterface : Items)
	{
		TotalItemsThatCanBeAdded += static_cast<int32>(CanAddItem(ItemInterface));
	}
	return TotalItemsThatCanBeAdded;
}

bool ULimenGridInventoryComponent::IsEmpty() const
{
	for (const FInventoryCell& Cell : Cells)
	{
		if (UNLIKELY(Cell.IsOccupied()))
		{
			return false;
		}
	}
	return true;
}

bool ULimenGridInventoryComponent::IsFull() const
{
	for (const FInventoryCell& Cell : Cells)
	{
		if (UNLIKELY(!Cell.IsOccupied()))
		{
			return false;
		}
	}
	return true;
}

bool ULimenGridInventoryComponent::AddItem(const FItemScriptInterface& Item, const FIntVector2& Coordinates, const bool bRotate)
{
	FInventoryCell* ParentCell;
	if (!AddItemInternal(Item, Coordinates, ParentCell, bRotate)) { return false; }
	ItemAddedInternal(Item, FInventoryCellUpdate(Coordinates, ParentCell, bRotate));
	return true;
}

ULimenGridInventoryComponent::FItemScriptInterface ULimenGridInventoryComponent::GetItem(const FIntVector2& Coordinates)
{
	FInventoryCell* ParentCell;
	FItemScriptInterface OutGridItem = GetItemInternal(nullptr, Coordinates, ParentCell);
	if (!OutGridItem) { return nullptr; }
	
	const FIntVector2 RootCoordinates = IndexToCoordinate(static_cast<int32>(ParentCell - Cells.GetData()));
	ItemRemovedInternal(OutGridItem, FInventoryCellUpdate(RootCoordinates, ParentCell));
	return OutGridItem;
}

TArray<ULimenGridInventoryComponent::FItemScriptInterface> ULimenGridInventoryComponent::PeekItems(
	const FIntVector2& Coordinates) const
{
	const int32 CellIndex = CoordinateToIndex(Coordinates);
	const FInventoryCell* ParentCell = Cells[CellIndex].IsParent() ? &Cells[CellIndex] : Cells[CellIndex].GetParent();
	check(ParentCell)

	TArray<FItemScriptInterface> Out;
	for (const FItemScriptInterface& Item : ParentCell->PeekItems())
	{
		Out.Push(Item);
	}

	return Out;
}

bool ULimenGridInventoryComponent::CanAddItem(const FItemScriptInterface& Item, FIntVector2& OutCoordinates,
                                              bool& bOutRotate) const
{
	if (!Item) { return false; }
	if (ContainsItem(Item)) { return false; }

	static TArray<bool> FlipFlop = { false, true };
	auto& X = OutCoordinates.X;
	auto& Y = OutCoordinates.Y;
	for (X = 0; X < Size.X; ++X)
	{
		for (Y = 0; Y < Size.Y; ++Y)
		{
			for (const bool& bRotate : FlipFlop)
			{
				if (const FIntVector2 CurrentCoordinates(X, Y); CanAddItemAt(Item, CurrentCoordinates, bRotate))
				{
					bOutRotate = bRotate;
					return true;
				}
			}
		}
	}
	return false;
}

bool ULimenGridInventoryComponent::CanAddItemAt(const FItemScriptInterface& Item, const FIntVector2& Coordinates, const bool bRotate) const
{
	check(Item)

	if (!ItemDatabase) { return false; }
	if (ContainsItem(Item)) { return false; }
	
	const FGridItemDefinition* ItemDefinition = ItemDatabase->GetItemDefinition(Item);
	if (!ItemDefinition) { return false; }
	const FIntVector2 ItemSize = bRotate ? Limen::Math::SwizzleIntVector2(ItemDefinition->Size) : ItemDefinition->Size;
	if (!IsRegionValid(Coordinates, ItemSize)) { return false; }

	for (int X = Coordinates.X; X < Coordinates.X + ItemSize.X; ++X)
	{
		for (int Y = Coordinates.Y; Y < Coordinates.Y + ItemSize.Y; ++Y)
		{
			const FIntVector2 CurrentCoordinates(X, Y);
			const int32 CurrentIndex = CoordinateToIndex(CurrentCoordinates);

			check(Cells.IsValidIndex(CurrentIndex));

			const FInventoryCell& CurrentCell = Cells[CurrentIndex];
			const auto& CurrentCellItems = CurrentCell.PeekItems();

			const bool bIsFree = !CurrentCell.IsOccupied();
			const bool bIsSameItem = CurrentCellItems.Contains(Item);
			const bool bCanStack = CurrentCell.GetDefinition()->Class == ItemDefinition->Class && ItemDefinition->
				bCanStack;

			if (!bIsFree && !bIsSameItem)
			{
				return bCanStack && bRotate == CurrentCell.IsItemRotated() && CurrentCell.IsParent() &&
					CurrentCoordinates == Coordinates && CurrentCellItems.Num() < CurrentCell.GetDefinition()->StackLimit;
			}
		}
	}

	return true;
}

int32 ULimenGridInventoryComponent::CanAddStackAt(const TArray<FItemScriptInterface>& Items,
                                                 const FIntVector2& Coordinates, const bool bRotate) const
{
	int32 TotalItemsThatCanBeAdded = 0;
	for (const FItemScriptInterface& Item : Items)
	{
		check(Item)
		TotalItemsThatCanBeAdded += static_cast<int32>(CanAddItemAt(Item, Coordinates, bRotate));
	}

	return TotalItemsThatCanBeAdded;
}

bool ULimenGridInventoryComponent::CanMoveItemTo(const FItemScriptInterface& Item, const FIntVector2& Coordinates, const bool bRotate) const
{
	check(Item)

	return CountMovableItems({Item}, Coordinates, bRotate) > 0;
}

int32 ULimenGridInventoryComponent::CanMoveStackTo(const TArray<FItemScriptInterface>& Items,
	const FIntVector2& Coordinates, const bool bRotate) const
{
	return CountMovableItems(Items, Coordinates, bRotate);
}

int32 ULimenGridInventoryComponent::CountMovableItems(const TArray<FItemScriptInterface>& Items,
	const FIntVector2& Coordinates, const bool bRotate) const
{
	if (!ItemDatabase || Items.IsEmpty()) { return 0; }

	bool bIsUnchanged = true;
	for (const FItemScriptInterface& Item : Items)
	{
		check(Item)
		if (!ContainsItem(Item)) { return 0; }
		const FIntVector2 RootCoordinates = GetItemCoordinates(Item);
		bIsUnchanged &= RootCoordinates == Coordinates && GetCell(RootCoordinates)->IsItemRotated() == bRotate;
	}
	if (bIsUnchanged) { return Items.Num(); }
	
	const FGridItemDefinition* ItemDefinition = ItemDatabase->GetItemDefinition(Items[0]);
	if (!ItemDefinition) { return 0; }
	const FIntVector2 ItemSize = bRotate ? Limen::Math::SwizzleIntVector2(ItemDefinition->Size) : ItemDefinition->Size;
	if (!IsRegionValid(Coordinates, ItemSize)) { return 0; }

	for (int X = Coordinates.X; X < Coordinates.X + ItemSize.X; ++X)
	{
		for (int Y = Coordinates.Y; Y < Coordinates.Y + ItemSize.Y; ++Y)
		{
			const FIntVector2 CurrentCoordinates(X, Y);
			const int32 CurrentIndex = CoordinateToIndex(CurrentCoordinates);

			check(Cells.IsValidIndex(CurrentIndex));

			const FInventoryCell& CurrentCell = Cells[CurrentIndex];
			const auto& CurrentCellItems = CurrentCell.PeekItems();

			// A cell is free for this move if it is empty or every item in it is moving.
			const bool bIsVacated = !CurrentCellItems.ContainsByPredicate([&Items] (const FItemScriptInterface& Other)
			{
				return !Items.Contains(Other);
			});
			if (bIsVacated) { continue; }

			const bool bCanStack = CurrentCell.GetDefinition()->Class == ItemDefinition->Class && ItemDefinition->
				bCanStack;

			if (!bCanStack || bRotate != CurrentCell.IsItemRotated() || !CurrentCell.IsParent() ||
				CurrentCoordinates != Coordinates)
			{
				return 0;
			}
			return FMath::Clamp(CurrentCell.GetDefinition()->StackLimit - CurrentCellItems.Num(), 0, Items.Num());
		}
	}

	return Items.Num();
}

void ULimenGridInventoryComponent::AddItemChecked(const FItemScriptInterface& Item)
{
	FIntVector2 Coordinates;
	bool bRotate;
	verify(CanAddItem(Item, Coordinates, bRotate))
	verify(AddItem(Item, Coordinates, bRotate))
}

void ULimenGridInventoryComponent::AddItems(TArray<FItemScriptInterface>& Items, const FIntVector2& Coordinates, const bool bRotate)
{
	while (true)
	{
		if (Items.IsEmpty()) { break; }
		FItemScriptInterface Item = Items.Pop();

		check(!ContainsItem(Item))
		if (!CanAddItemAt(Item, Coordinates, bRotate))
		{
			Items.Push(Item);
			break;
		}
		AddItem(Item, Coordinates, bRotate);
	}
}

bool ULimenGridInventoryComponent::MoveItem(const FItemScriptInterface& Item, const FIntVector2& NewCoordinates, const bool bRotate)
{
	if (!CanMoveItemTo(Item, NewCoordinates, bRotate)) { return false; }
	
	const FIntVector2 CurrentItemCoordinates = GetItemCoordinates(Item);
	
	check(PeekItems(CurrentItemCoordinates).Contains(Item))
	const bool bCurrentRotation = GetCell(CurrentItemCoordinates)->IsItemRotated();
	
	FInventoryCell* OldParentCell;
	if (GetItemInternal(Item, CurrentItemCoordinates, OldParentCell).GetObject() != Item.GetObject())
	{
		return false;
	}
	
	FInventoryCell* NewParentCell;
	if (!AddItemInternal(Item, NewCoordinates, NewParentCell, bRotate))
	{
		verify(AddItemInternal(Item, CurrentItemCoordinates, NewParentCell, bCurrentRotation))
		return false;
	}
	
	FInventoryCellUpdate OldCell(CurrentItemCoordinates, OldParentCell, bCurrentRotation);
	FInventoryCellUpdate NewCell(NewCoordinates, NewParentCell, bRotate);
	
	ItemMovedInternal(Item, MoveTemp(OldCell), MoveTemp(NewCell));
	
	return true;
}

int32 ULimenGridInventoryComponent::MoveItemStack(const FIntVector2& From, const FIntVector2& To, const bool bRotate)
{
	const TArray<FItemScriptInterface> ItemsCopy = Cells[CoordinateToIndex(From)].PeekItems();
	if (CanMoveStackTo(ItemsCopy, To, bRotate) <= 0) { return 0; }

	const FIntVector2 SourceCoordinates = GetItemCoordinates(ItemsCopy[0]);
	const bool bSourceRotated = GetCell(SourceCoordinates)->IsItemRotated();
	if (SourceCoordinates == To && bSourceRotated == bRotate) { return ItemsCopy.Num(); }

	// Lift the whole stack first so that it cannot block its own destination.
	FInventoryCell* OldParentCell = nullptr;
	for (const FItemScriptInterface& Item : ItemsCopy)
	{
		verify(GetItemInternal(Item, SourceCoordinates, OldParentCell))
	}

	TArray<FItemScriptInterface> MovedItems;
	FInventoryCell* NewParentCell = nullptr;
	for (const FItemScriptInterface& Item : ItemsCopy)
	{
		FInventoryCell* TargetCell = nullptr;
		if (AddItemInternal(Item, To, TargetCell, bRotate))
		{
			NewParentCell = TargetCell;
			MovedItems.Push(Item);
		}
		else
		{
			verify(AddItemInternal(Item, SourceCoordinates, TargetCell, bSourceRotated))
		}
	}

	for (const FItemScriptInterface& Item : MovedItems)
	{
		ItemMovedInternal(Item, FInventoryCellUpdate(SourceCoordinates, OldParentCell, bSourceRotated),
			FInventoryCellUpdate(To, NewParentCell, bRotate));
	}
	return MovedItems.Num();
}

TArray<ULimenGridInventoryComponent::FItemScriptInterface> ULimenGridInventoryComponent::GetItemStack(
	const FIntVector2& Coordinates)
{
	TArray<FItemScriptInterface> Out;
	while (FItemScriptInterface Item = GetItem(Coordinates)) { Out.Push(Item); }
	return Out;
}

FIntVector2 ULimenGridInventoryComponent::GetItemCoordinates(const FItemScriptInterface& Item) const
{
	int32 Index = 0;
	for (const FInventoryCell& Cell : Cells)
	{
		if (Cell.PeekItems().Contains(Item))
		{
			return IndexToCoordinate(Index);
		}
		++Index;
	}

	return FIntVector2(INDEX_NONE);
}

FIntVector2 ULimenGridInventoryComponent::GetSize() const
{
	return Size;
}

ULimenGridItemDatabase* ULimenGridInventoryComponent::GetItemDatabase() const
{
	return ItemDatabase.Get();
}

const ULimenGridInventoryComponent::FInventoryCell* ULimenGridInventoryComponent::GetCell(
	const FIntVector2& Coordinates) const
{
	return &Cells[CoordinateToIndex(Coordinates)];
}

void ULimenGridInventoryComponent::ReplicateAddItem(const FItemScriptInterface& Item, const FIntVector2& Coordinates, const bool bRotated)
{
	check(Item)
	check(GetOwner() && GetOwner()->HasAuthority())

	const int32 Index = ReplicatedItems.Items.Add(FLimenReplicatedGridInventoryItem(Item->GetActor(), Coordinates, bRotated));
	ReplicatedItems.MarkItemDirty(ReplicatedItems.Items[Index]);
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ReplicatedItems, this)
}

void ULimenGridInventoryComponent::ReplicateRemoveItem(const FItemScriptInterface& Item, const FIntVector2& Coordinates)
{
	check(Item)
	check(GetOwner() && GetOwner()->HasAuthority())

	const int32 Index = ReplicatedItems.Items.IndexOfByPredicate(
		[Item] (const FLimenReplicatedGridInventoryItem& Test)
		{
			return Test.ItemInstance == Item->GetActor();
		});
	check(ReplicatedItems.Items.IsValidIndex(Index))
	
	ReplicatedItems.Items.RemoveAt(Index);
	ReplicatedItems.MarkArrayDirty();
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ReplicatedItems, this)
}

void ULimenGridInventoryComponent::ReplicateMoveItem(const FItemScriptInterface& Item, const FIntVector2& NewCoordinates, bool bRotated)
{
	check(Item)
	check(GetOwner() && GetOwner()->HasAuthority())
	
	const int32 Index = ReplicatedItems.Items.IndexOfByPredicate(
		[Item] (const FLimenReplicatedGridInventoryItem& Test)
		{
			return Test.ItemInstance == Item->GetActor();
		});
	check(ReplicatedItems.Items.IsValidIndex(Index))
	
	FLimenReplicatedGridInventoryItem& ReplicatedItemRef = ReplicatedItems.Items[Index];
	ReplicatedItemRef.Coordinates = NewCoordinates;
	ReplicatedItemRef.bRotated = bRotated;
	ReplicatedItems.MarkItemDirty(ReplicatedItemRef);
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ReplicatedItems, this)
}

int32 ULimenGridInventoryComponent::CoordinateToIndex(const FIntVector2& Coordinate) const
{
	check(Coordinate.X >= 0)
	check(Coordinate.Y >= 0)
	check(Coordinate.X < Size.X)
	check(Coordinate.Y < Size.Y)
	return Coordinate.Y * Size.X + Coordinate.X;
}

FIntVector2 ULimenGridInventoryComponent::IndexToCoordinate(const int32 Index) const
{
	check(Index >= 0)
	return FIntVector2(Index % Size.X, Index / Size.X);
}

bool ULimenGridInventoryComponent::IsLocationValid(const FIntVector2& Location) const
{
	if (Location.X < 0 || Location.X >= Size.X || Location.Y < 0 || Location.Y >= Size.Y)
	{
		return false;
	}

	return IsIndexValid(CoordinateToIndex(Location));
}

bool ULimenGridInventoryComponent::IsRegionValid(const FIntVector2& Origin, const FIntVector2& Extent) const
{
	for (int X = 0; X < Extent.X; ++X)
	{
		for (int Y = 0; Y < Extent.Y; ++Y)
		{
			if (!IsLocationValid(Origin + FIntVector2(X, Y)))
			{
				return false;
			}
		}
	}

	return true;
}

bool ULimenGridInventoryComponent::IsIndexValid(const int32 Index) const
{
	return Cells.IsValidIndex(Index);
}

void ULimenGridInventoryComponent::ItemAddedInternal(const FItemScriptInterface& Item, const FInventoryCellUpdate& Cell)
{
	if (!Item) { return; }
	
	check(GetCell(Cell.ItemRootCoordinate) == Cell.ParentCell)
	check(Cell.ParentCell->PeekItems().Contains(Item))
	
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		ReplicateAddItem(Item, Cell.ItemRootCoordinate, Cell.bRotated);
	}
	
	OnItemAdded.Broadcast(Item);
	OnItemUpdated.Broadcast(Item);
	OnInventoryUpdated.Broadcast(this);
}

void ULimenGridInventoryComponent::ItemRemovedInternal(const FItemScriptInterface& Item, const FInventoryCellUpdate& Cell)
{
	if (!Item) { return; }
	
	check(GetCell(Cell.ItemRootCoordinate) == Cell.ParentCell)
	check(!Cell.ParentCell->PeekItems().Contains(Item))
		
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		ReplicateRemoveItem(Item, Cell.ItemRootCoordinate);
	}
	
	OnItemRemoved.Broadcast(Item);
	OnItemUpdated.Broadcast(Item);
	OnInventoryUpdated.Broadcast(this);
}

void ULimenGridInventoryComponent::ItemMovedInternal(const FItemScriptInterface& Item,
	const FInventoryCellUpdate& Previous, const FInventoryCellUpdate& New)
{
	if (!Item) { return; }
		
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		ReplicateMoveItem(Item, New.ItemRootCoordinate, New.bRotated);
	}
	
	OnInventoryUpdated.Broadcast(this);
}

bool ULimenGridInventoryComponent::AddItemInternal(const FItemScriptInterface& Item, const FIntVector2& Coordinates,
												   FInventoryCell*& OutParentCell, const bool bRotate)
{
	if (!ItemDatabase) { return false; }
	if (!Item) { return false; }
	if (!CanAddItemAt(Item, Coordinates, bRotate)) { return false; }

	const FGridItemDefinition* ItemDefinition = ItemDatabase->GetItemDefinition(Item);
	if (!ItemDefinition) { return false; }
	const FIntVector2 ItemSize = bRotate ? Limen::Math::SwizzleIntVector2(ItemDefinition->Size) : ItemDefinition->Size;
	check(IsRegionValid(Coordinates, ItemSize))

	const int32 ParentCellIndex = CoordinateToIndex(Coordinates);

	if (Cells[ParentCellIndex].IsOccupied())
	{
		// Stacking: the footprint already exists, so only the stack changes.
		Cells[ParentCellIndex].AddItem(Item);
		OutParentCell = &Cells[ParentCellIndex];
		return true;
	}
	
	Cells[ParentCellIndex] = FInventoryCell::MakeParent(*ItemDefinition, Item, bRotate);
	
	for (int X = Coordinates.X; X < Coordinates.X + ItemSize.X; ++X)
	{
		for (int Y = Coordinates.Y; Y < Coordinates.Y + ItemSize.Y; ++Y)
		{
			const FIntVector2 CurrentCoordinates(X, Y);
			if (CurrentCoordinates == Coordinates) { continue; }

			const int32 CurrentIndex = CoordinateToIndex(CurrentCoordinates);
			check(Cells.IsValidIndex(CurrentIndex));

			Cells[CurrentIndex] = FInventoryCell::MakeChild(&Cells[ParentCellIndex]);
			Cells[ParentCellIndex].AddChild(&Cells[CurrentIndex]);
		}
	}
	
	OutParentCell = &Cells[ParentCellIndex];
	return true;
}

ILimenInventory::FItemScriptInterface ULimenGridInventoryComponent::GetItemInternal(const FItemScriptInterface& Item,
																					const FIntVector2& Coordinates,
																					FInventoryCell*& OutParentCell)
{
	if (!ItemDatabase) { return nullptr; }

	const int32 CellIndex = CoordinateToIndex(Coordinates);
	FInventoryCell& ParentCell = Cells[CellIndex].IsParent() ? Cells[CellIndex] : *Cells[CellIndex].GetParent();

	if (!ParentCell.IsOccupied()) { return nullptr; }

	// Remove the item from the cell
	FItemScriptInterface OutGridItem;
	if (Item)
	{
		if (ParentCell.GetItem(Item)) { OutGridItem = Item;}
	}
	else
	{
		OutGridItem = ParentCell.GetItem();
	}

	// Check if there are no more items stacked in the cell
	if (!ParentCell.IsOccupied())
	{
		// Clean up the cells if there are no items left
		for (auto* Child : ParentCell.GetChildren())
		{
			check(Child)
			*Child = FInventoryCell::MakeParent();
		}
		ParentCell = FInventoryCell::MakeParent();
	}
	
	const int32 Index = Cells.IndexOfByPredicate([&ParentCell](const FInventoryCell& Test)
	{
		return &Test == &ParentCell;
	});
	check(Index != INDEX_NONE)
	
	OutParentCell = &ParentCell;
	return OutGridItem;
}
