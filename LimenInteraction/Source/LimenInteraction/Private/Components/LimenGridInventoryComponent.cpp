// Copyright FaceSoftware. All rights reserved.


#include "Components/LimenGridInventoryComponent.h"

#include "DataAssets/LimenGridItemDatabase.h"


FGridInventoryCell FGridInventoryCell::MakeParent()
{
	return FGridInventoryCell();
}

FGridInventoryCell FGridInventoryCell::MakeParent(const FGridItemDefinition& Definition, const TScriptInterface<ILimenInventoryItem>& InItem)
{
	FGridInventoryCell Out;
	Out.Items.Push(InItem);
	Out.GridItemDefinition = Definition;
	return Out;
}

FGridInventoryCell FGridInventoryCell::MakeParent(const FGridItemDefinition& Definition, const TArray<TScriptInterface<ILimenInventoryItem>>& InItems)
{
	FGridInventoryCell Out;
	Out.Items.Append(InItems);

#if !UE_BUILD_SHIPPING
	// Validate that all items on the cell are of the same class
	const UClass* Class = nullptr;
	for (const TScriptInterface<ILimenInventoryItem>& Item : InItems)
	{
		if (!Class) { Class = Item->GetActor()->GetClass(); }
		check(Class == Item->GetActor()->GetClass());
	}
#endif
	
	Out.GridItemDefinition = Definition;
	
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

FGridInventoryCell::FGridInventoryCell() : ParentCell(nullptr)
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
	if (ParentCell) { ParentCell->AddChild(Child); return; }
	ChildCells.Push(Child);
}

const FGridItemDefinition* FGridInventoryCell::GetDefinition() const
{
	return &GridItemDefinition;
}

void FGridInventoryCell::AddItem(const TScriptInterface<ILimenInventoryItem>& Item)
{
	if (ParentCell) { ParentCell->AddItem(Item); return; }
	
	check(Item)
	check(Item->GetActor()->GetClass() == GridItemDefinition.Class)
	Items.Push(Item);
}

FInventoryCellUpdate::FInventoryCellUpdate(const FIntVector2& InCoord, const FGridInventoryCell* InCell)
	: Coordinate(InCoord), Cell(InCell)
{
}

ULimenGridInventoryComponent::ULimenGridInventoryComponent()
{
}

void ULimenGridInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	Cells.AddDefaulted(Size.X * Size.Y);
}

FInventoryUpdate& ULimenGridInventoryComponent::GetOnInventoryUpdated()
{
	static FInventoryUpdate Temp;
	return Temp;
}

FInventoryUpdate& ULimenGridInventoryComponent::GetOnInventoryRefreshed()
{
	static FInventoryUpdate Temp;
	return Temp;
}

FInventoryItemUpdate& ULimenGridInventoryComponent::GetOnItemFailedToAdd()
{
	static FInventoryItemUpdate Temp;
	return Temp;
}

FInventoryItemUpdate& ULimenGridInventoryComponent::GetOnItemAdded()
{
	return OnItemAdded;
}

FInventoryItemUpdate& ULimenGridInventoryComponent::GetOnItemRemoved()
{
	static FInventoryItemUpdate Temp;
	return Temp;
}

FInventoryItemUpdate& ULimenGridInventoryComponent::GetOnItemUpdated()
{
	static FInventoryItemUpdate Temp;
	return Temp;
}

bool ULimenGridInventoryComponent::CanPutItemAt(const TScriptInterface<ILimenInventoryItem>& Item, const FIntVector2& Coordinates) const
{
	check(Item)
	
	if (!ItemDatabase) { return false; }
	
	const FGridItemDefinition& ItemDefinition = ItemDatabase->GetItemDefinitionChecked(Item);
	const FIntVector2 ItemSize = ItemDefinition.Size;
	if (!IsRegionValid(Coordinates, ItemSize)) { return false; }	
	
	for (int X = Coordinates.X; X < Coordinates.X + ItemSize.X; ++X)
	{
		for (int Y = Coordinates.Y; Y < Coordinates.Y + ItemSize.Y; ++Y)
		{
			const FIntVector2 CurrentCoordinates(X, Y);
			const int32 CurrentIndex = CoordinateToIndex(CurrentCoordinates);

			check(Cells.IsValidIndex(CurrentIndex));
			
			const FGridInventoryCell& CurrentCell = Cells[CurrentIndex];
			const auto& CurrentCellItems = CurrentCell.PeekItems();
			
			const bool bIsFree = !CurrentCell.IsOccupied();
			const bool bIsSameItem = CurrentCellItems.Contains(Item);
			const bool bCanStack = CurrentCell.GetDefinition()->Class == ItemDefinition.Class && ItemDefinition.bCanStack;

			if (!bIsFree && !bIsSameItem)
			{
				return bCanStack && CurrentCoordinates == Coordinates && CurrentCellItems.Num() < CurrentCell.GetDefinition()->StackLimit;
			}
		}
	}
	
	return true;
}

bool ULimenGridInventoryComponent::CanPutStackAt(const TArray<TScriptInterface<ILimenInventoryItem>>& Items, const FIntVector2& Coordinates) const
{
	for (const TScriptInterface<ILimenInventoryItem>& Item : Items)
	{
		check(Item)
		return CanPutItemAt(Item, Coordinates);
	}
	
	return false;
}

void ULimenGridInventoryComponent::AddItem(const TScriptInterface<ILimenInventoryItem>& Item, const FIntVector2& Coordinates)
{
	if (!ItemDatabase) { return; }
	if (!Item) { return; }
	
	check(CanPutItemAt(Item, Coordinates))

	const FGridItemDefinition ItemDefinition = ItemDatabase->GetItemDefinitionChecked(Item);
	const FIntVector2 ItemSize = ItemDefinition.Size;
	check(IsRegionValid(Coordinates, ItemSize))

	TArray<FInventoryCellUpdate> UpdatedCells;
	const int32 ParentCellIndex = CoordinateToIndex(Coordinates);
	
	if (Cells[ParentCellIndex].IsOccupied())
	{
		Cells[ParentCellIndex].AddItem(Item);
	}
	else
	{
		Cells[ParentCellIndex] = FGridInventoryCell::MakeParent(ItemDefinition, Item);
	}
	UpdatedCells.Push(FInventoryCellUpdate(Coordinates, &Cells[ParentCellIndex]));
	
	
	for (int X = Coordinates.X; X < Coordinates.X + ItemSize.X; ++X)
	{
		for (int Y = Coordinates.Y; Y < Coordinates.Y + ItemSize.Y; ++Y)
		{
			const FIntVector2 CurrentCoordinates(X, Y);
			if (CurrentCoordinates == Coordinates) { continue; }
			
			const int32 CurrentIndex = CoordinateToIndex(CurrentCoordinates);
			check(Cells.IsValidIndex(CurrentIndex));
			
			Cells[CurrentIndex] = FGridInventoryCell::MakeChild(&Cells[ParentCellIndex]);
			Cells[ParentCellIndex].AddChild(&Cells[CurrentIndex]);
			UpdatedCells.Push(FInventoryCellUpdate(CurrentCoordinates, &Cells[CurrentIndex]));
		}
	}
	
	OnCellUpdated.Broadcast(UpdatedCells);
	OnItemAdded.Broadcast(Item);
}

void ULimenGridInventoryComponent::AddItem(AActor* Item, const FIntVector2& Coordinates)
{
	return AddItem(TScriptInterface<ILimenInventoryItem>(Item), Coordinates);
}

bool ULimenGridInventoryComponent::AddItem(const TScriptInterface<ILimenInventoryItem>& Item)
{
	if (!Item) { return false; }

	for (int X = 0; X < Size.X; ++X)
	{
		for (int Y = 0; Y < Size.Y; ++Y)
		{
			if (const FIntVector2 CurrentCoordinates(X, Y); CanPutItemAt(Item, CurrentCoordinates))
			{
				AddItem(Item, CurrentCoordinates);
				return true;
			}
		}
	}
	return false;
}

bool ULimenGridInventoryComponent::AddItem(AActor* Item)
{
	return AddItem(TScriptInterface<ILimenInventoryItem>(Item));
}

void ULimenGridInventoryComponent::AddItems(TArray<TScriptInterface<ILimenInventoryItem>>& Items, const FIntVector2& Coordinates)
{
	while (true)
	{
		if (Items.IsEmpty()) { break; }
		TScriptInterface<ILimenInventoryItem> Item = Items.Pop();

		check(!ContainsItem(Item))
		if (!CanPutItemAt(Item, Coordinates))
		{
			Items.Push(Item);
			break;
		}
		AddItem(Item, Coordinates);
	}
}

void ULimenGridInventoryComponent::MoveItem(const TScriptInterface<ILimenInventoryItem>& Item, const FIntVector2& NewCoordinates)
{
	check(ContainsItem(Item))
	check(CanPutItemAt(Item, NewCoordinates))
	
	GetItem(Item);
	AddItem(Item, NewCoordinates);
}

void ULimenGridInventoryComponent::MoveItemStack(const FIntVector2& From, const FIntVector2& To)
{
	for (const TScriptInterface<ILimenInventoryItem>& Item : Cells[CoordinateToIndex(From)].PeekItems())
	{
		if (!CanPutItemAt(Item, To)) { break; }
		GetItem(Item);
		AddItem(Item, To);
	}
}

TScriptInterface<ILimenInventoryItem> ULimenGridInventoryComponent::GetItem(const FIntVector2& Coordinates)
{
	if (!ItemDatabase) { return nullptr; }
	
	const int32 CellIndex = CoordinateToIndex(Coordinates);
	FGridInventoryCell* ParentCell = Cells[CellIndex].IsParent() ? &Cells[CellIndex] : Cells[CellIndex].GetParent();
	check(ParentCell)
	
	if (!ParentCell->IsOccupied()) { return nullptr; }
	
	TScriptInterface<ILimenInventoryItem> OutGridItem = ParentCell->GetItem();
	const FGridItemDefinition& Definition = ItemDatabase->GetItemDefinitionChecked(OutGridItem);
	
	TArray<FInventoryCellUpdate> UpdatedCells;
	if (!ParentCell->IsOccupied())
	{
		for (auto* Child : ParentCell->GetChildren())
		{
			check(Child)
			*Child = FGridInventoryCell::MakeParent();
		}
		*ParentCell = FGridInventoryCell::MakeParent();

		for (int Y = Coordinates.Y; Y < Coordinates.Y + Definition.Size.Y; ++Y)
		for (int X = Coordinates.X; X < Coordinates.X + Definition.Size.X; ++X)
		{
			const FIntVector2 CurrentCoordinates(X, Y);
			UpdatedCells.Push(FInventoryCellUpdate(CurrentCoordinates, &Cells[CoordinateToIndex(CurrentCoordinates)]));
		}
		OnCellUpdated.Broadcast(UpdatedCells);
	}
	else
	{
		const int32 Index = Cells.IndexOfByPredicate([&ParentCell] (const FGridInventoryCell& Test)
		{
			return &Test == ParentCell;
		});
		check(Index != INDEX_NONE)

		UpdatedCells.Push(FInventoryCellUpdate(IndexToCoordinate(Index), ParentCell));
		OnCellUpdated.Broadcast(UpdatedCells);
	}
	
	return OutGridItem;
}

TArray<TScriptInterface<ILimenInventoryItem>> ULimenGridInventoryComponent::GetItemStack(const FIntVector2& Coordinates)
{
	TArray<TScriptInterface<ILimenInventoryItem>> Out;
	while (TScriptInterface<ILimenInventoryItem> Item = GetItem(Coordinates)) { Out.Push(Item); }
	return Out;
}

void ULimenGridInventoryComponent::GetItem(const TScriptInterface<ILimenInventoryItem>& Item)
{
	check(ContainsItem(Item))
	GetItem(GetItemCoordinates(Item));
}

TArray<TScriptInterface<ILimenInventoryItem>> ULimenGridInventoryComponent::PeekItems(const FIntVector2& Coordinates) const
{
	const int32 CellIndex = CoordinateToIndex(Coordinates);
	const FGridInventoryCell* ParentCell = Cells[CellIndex].IsParent() ? &Cells[CellIndex] : Cells[CellIndex].GetParent();
	check(ParentCell)
	
	TArray<TScriptInterface<ILimenInventoryItem>> Out;
	for (const TScriptInterface<ILimenInventoryItem>& Item : ParentCell->PeekItems())
	{
		Out.Push(Item);
	}
	
	return Out;
}

TArray<TScriptInterface<ILimenInventoryItem>> ULimenGridInventoryComponent::PeekItems(const TSubclassOf<AActor>& Class) const
{
	TSet<TScriptInterface<ILimenInventoryItem>> Out;
	for (int X = 0; X < Size.X; ++X)
	for (int Y = 0; Y < Size.Y; ++Y)
	{
		TArray Items = PeekItems(FIntVector2(X, Y));
		if (Items.IsEmpty()) { continue; }
		
		if (Items[0] && Items[0]->GetActor()->IsA(Class))
		{
			Out.Append(Items);
		}
	}
	
	return Out.Array();
}

bool ULimenGridInventoryComponent::ContainsItem(const TScriptInterface<ILimenInventoryItem>& Item) const
{
	for (const FGridInventoryCell& Cell : Cells)
	{
		if (Cell.PeekItems().Contains(Item))
		{
			return true;
		}
	}
	return false;
}

FIntVector2 ULimenGridInventoryComponent::GetItemCoordinates(const TScriptInterface<ILimenInventoryItem>& Item) const
{
	int32 Index = 0;
	for (const FGridInventoryCell& Cell : Cells)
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

const FGridInventoryCell* ULimenGridInventoryComponent::GetCell(const FIntVector2& Coordinates) const
{
	return &Cells[CoordinateToIndex(Coordinates)];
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
