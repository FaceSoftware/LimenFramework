// Copyright FaceSoftware. All rights reserved.


#include "Widgets/LimenGridInventoryWidget.h"

#include "LogMacros/LimenInteractionLogMacros.h"
#include "LogMacros/LimenLogMacros.h"
#include "Widgets/LimenGridInventoryEntryWidget.h"


BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION

SLATE_IMPLEMENT_WIDGET(SLimenGridInventory)

void SLimenGridInventory::PrivateRegisterAttributes(FSlateAttributeInitializer& AttributeInitializer)
{
}

SLimenGridInventory::SLimenGridInventory()
{
}

void SLimenGridInventory::Construct(const FArguments& InArgs)
{
	SetInventory(InArgs._Inventory);
	CellSize = InArgs._CellSize;	
	CellWidgetClass = InArgs._CellWidget;
	ItemDisplayWidgetClass = InArgs._ItemDisplayWidget;
	RotateItemKey = InArgs._RotateItemKey;
	DragDropDecoratorWidget = InArgs._DragDropDecoratorWidget;
	
	CreateInventoryGrid();
}

void SLimenGridInventory::SetInventory(ULimenGridInventoryComponent* InInventory)
{
	if (InventoryComponent.IsValid())
	{
		InventoryComponent.Get()->OnInventoryUpdated.Remove(InventoryUpdateDelegateHandle);
	}
	
	InventoryComponent = TWeakObjectPtr(InInventory);
	if (InventoryComponent.IsValid())
	{
		InventorySize = InventoryComponent.Get()->GetSize();
		InventoryUpdateDelegateHandle = InventoryComponent.Get()->GetOnInventoryUpdated().AddSP(this, &ThisClass::InventoryUpdate);
	}
	else
	{
		InventorySize = FIntVector2::ZeroValue;
	}
	
	CreateInventoryGrid();
}

bool SLimenGridInventory::SupportsKeyboardFocus() const
{
	// return SCompoundWidget::SupportsKeyboardFocus();
	return true;
}

FReply SLimenGridInventory::OnDragOver(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent)
{
	FIntVector2 CellCoordinates;
	{
		const TOptional<FVector2D> HoveredRootCellCoordinates = GetRootCellCoordinates(MyGeometry, DragDropEvent);
		if (!HoveredRootCellCoordinates.IsSet()) { return FReply::Unhandled(); }
		
		CellCoordinates.X = FMath::RoundHalfFromZero(HoveredRootCellCoordinates.GetValue().X);
		CellCoordinates.Y = FMath::RoundHalfFromZero(HoveredRootCellCoordinates.GetValue().Y);
	}

	const TSet<FIntVector2> PlacementCells = GetPlacementCells(CellCoordinates, DragDropEvent);
	if (PlacementCells.IsEmpty()) { return FReply::Unhandled(); }
	
	ClearHighlightedCells();
	
	const TSharedPtr Operation = DragDropEvent.GetOperationAs<FGridEntryDragDropOperation>();
	if (!Operation.IsValid()) { return FReply::Unhandled(); }
	
	ActiveDragDropOperation = Operation;
	const bool bRotateItem = Operation->ShouldRotateItem();

	const bool bValidOperation = 
		(
			Operation->GetBoundInventoryComponent() == InventoryComponent.Get() ?
				InventoryComponent.Get()->CanMoveStackTo(Operation->GetBoundItems(), CellCoordinates, bRotateItem):
				InventoryComponent.Get()->CanAddStackAt(Operation->GetBoundItems(), CellCoordinates, bRotateItem)
		) > 0;
	
	for (const FIntVector2& Cell : PlacementCells)
	{
		const int32 Index = Cell.Y * InventorySize.X + Cell.X;
		if (!GridCellWidgets.IsValidIndex(Index)) { return FReply::Unhandled(); }

		const TSharedRef<SLimenGridCell>& CellWidgetRef = GridCellWidgets[Index].ToSharedRef();
		if (bValidOperation)
		{
			CellWidgetRef->SetValidPlacementHighlight();
		}
		else
		{
			CellWidgetRef->SetInvalidPlacementHighlight();
		}
		HighlightedCells.Add(Cell);
	}
	
	return FReply::Handled();
}

FReply SLimenGridInventory::OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent)
{
	FIntVector2 CellCoordinates;
	{
		const TOptional<FVector2D> HoveredRootCellCoordinates = GetRootCellCoordinates(MyGeometry, DragDropEvent);
		if (!HoveredRootCellCoordinates.IsSet()) { return FReply::Unhandled(); }
		
		CellCoordinates.X = FMath::RoundHalfFromZero(HoveredRootCellCoordinates.GetValue().X);
		CellCoordinates.Y = FMath::RoundHalfFromZero(HoveredRootCellCoordinates.GetValue().Y);
	}
	
	const TSharedPtr Operation = DragDropEvent.GetOperationAs<FGridEntryDragDropOperation>();
	if (!Operation.IsValid()) { return FReply::Unhandled(); }
	
	const bool bRotateItem = Operation->ShouldRotateItem();
	
	if (Operation->GetBoundInventoryComponent() == InventoryComponent.Get())
	{
		if (InventoryComponent->CanMoveStackTo(Operation->GetBoundItems(), CellCoordinates, bRotateItem) > 0 &&
			InventoryComponent->MoveItemStack(Operation->GetCoordinates(), CellCoordinates, bRotateItem) <= 0)
		{
			STATIC_LIMEN_LOG(LogLimenInteraction, Warning, FString(TEXT("SLimenGridInventory")),
				TEXT("Could not move the dragged stack."));
		}
	}
	else if (ULimenGridInventoryComponent* SourceInventory = Operation->GetBoundInventoryComponent())
	{
		if (InventoryComponent->CanAddStackAt(Operation->GetBoundItems(), CellCoordinates, bRotateItem) > 0)
		{
			// The source cell is reset once emptied, so read its rotation first.
			const bool bSourceRotated = SourceInventory->GetCell(Operation->GetCoordinates())->IsItemRotated();
			auto Stack = SourceInventory->GetItemStack(Operation->GetCoordinates());
			InventoryComponent->AddItems(Stack, CellCoordinates, bRotateItem);
			
			if (!Stack.IsEmpty()) // return leftover items from the stack
			{
				SourceInventory->AddItems(Stack, Operation->GetCoordinates(), bSourceRotated);
			}
			
			for (const auto& Leftover : Stack)
			{
				STATIC_LIMEN_LOG(LogLimenInteraction, Warning, FString(TEXT("SLimenGridInventory")),
					TEXT("Could not return item to its source cell, placing it elsewhere. Item: %s"), *GetNameSafe(Leftover.GetObject()));
				if (!SourceInventory->AddItem(Leftover))
				{
					STATIC_LIMEN_LOG(LogLimenInteraction, Error, FString(TEXT("SLimenGridInventory")),
						TEXT("No space left for item in the source inventory. Item: %s"), *GetNameSafe(Leftover.GetObject()));
				}
			}
		}
	}

	ClearHighlightedCells();
	ActiveDragDropOperation.Reset();
	
	return FReply::Handled().EndDragDrop();
}

void SLimenGridInventory::OnDragLeave(const FDragDropEvent& DragDropEvent)
{
	SCompoundWidget::OnDragLeave(DragDropEvent);
	
	ActiveDragDropOperation.Reset();
	ClearHighlightedCells();
}

FReply SLimenGridInventory::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FReply ParentReply = SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
	if (ParentReply.IsEventHandled()) { return ParentReply; }
	
	if (InKeyEvent.GetKey() != RotateItemKey) { return FReply::Unhandled(); }
	if (!ActiveDragDropOperation.IsValid()) { return FReply::Unhandled(); }
	
	ActiveDragDropOperation->RotateItem();
	return FReply::Handled();
}

void SLimenGridInventory::InventoryUpdate(const TScriptInterface<ILimenInventory>& Inventory)
{
	CreateInventoryGrid();
}

FVector2D SLimenGridInventory::CursorPositionToCellCoordinate(const FGeometry& MyGeometry,
                                                                const FVector2D& ScreenCursorPosition) const
{
	// Screen to local space
	const FVector2D LocalPos = MyGeometry.AbsoluteToLocal(ScreenCursorPosition);

	// Local to cell coordinates
	if (GridCellWidgets.IsEmpty()) { return FVector2D(INDEX_NONE); }
	
	const float DesiredCellX = (LocalPos.X / CellSize.X);
	const float DesiredCellY = (LocalPos.Y / CellSize.Y);

	// Clamp to inventory bounds
	const FIntVector2 Size = InventorySize;
	const float TargetCellX = FMath::Clamp(DesiredCellX, 0.f, Size.X - 1.f);
	const float TargetCellY = FMath::Clamp(DesiredCellY, 0.f, Size.Y - 1.f);

	return FVector2D(TargetCellX, TargetCellY);
}

TOptional<FVector2D> SLimenGridInventory::GetRootCellCoordinates(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) const
{
	const FVector2D CursorPos = DragDropEvent.GetScreenSpacePosition();
	
	const TSharedPtr Operation = DragDropEvent.GetOperationAs<FGridEntryDragDropOperation>();
	if (!Operation.IsValid()) { return {}; }
	
	const FIntVector2 ItemSize = Operation->GetItemGridSize();
	const FVector2D ItemSizeFloat = FVector2D(ItemSize);

	// const FVector2D CoordinatesOffset = (FVector2D(Operation->GetItemGridSize()) - FVector2D(1.f)) / 2;
	const FVector2D CoordinatesOffset = ItemSizeFloat / 2;
	
	FVector2D RootCellCoordinates = CursorPositionToCellCoordinate(MyGeometry, CursorPos) - CoordinatesOffset;
	RootCellCoordinates.X = FMath::Clamp(RootCellCoordinates.X, 0, InventorySize.X - ItemSizeFloat.X);
	RootCellCoordinates.Y = FMath::Clamp(RootCellCoordinates.Y, 0, InventorySize.Y - ItemSizeFloat.Y);
	
	return RootCellCoordinates;
}

TSet<FIntVector2> SLimenGridInventory::GetPlacementCells(const FIntVector2& RootCell,
	const FDragDropEvent& DragDropEvent)
{
	const TSharedPtr Operation = DragDropEvent.GetOperationAs<FGridEntryDragDropOperation>();
	if (!Operation.IsValid()) { return {}; }
	
	TSet<FIntVector2> PlacementCells;
	for (int Y = RootCell.Y; Y < RootCell.Y + Operation->GetItemGridSize().Y; ++Y)
	for (int X = RootCell.X; X < RootCell.X + Operation->GetItemGridSize().X; ++X)
	{
		PlacementCells.Add(FIntVector2(X, Y));
	}
	
	return PlacementCells;
}

void SLimenGridInventory::ClearHighlightedCells()
{
	for (const auto& Cell : HighlightedCells)
	{
		const TSharedRef<SLimenGridCell>& EntryWidget = GridCellWidgets[Cell.Y * InventorySize.X + Cell.X].ToSharedRef();
		EntryWidget->RemoveHighlight();
	}
	HighlightedCells.Empty();
}

void SLimenGridInventory::CreateInventoryGrid()
{
	CellGridPanel = CreateCellGrid();
	ItemGridPanel = CreateItemGrid();
	
	const float AspectRatio = InventorySize.Y == 0 ? 1.f : static_cast<float>(InventorySize.X) / InventorySize.Y;
	
	ChildSlot
	[
		SNew(SOverlay)
		+SOverlay::Slot()
		[
			SNew(SBox)
			.MinAspectRatio(AspectRatio)
			.MaxAspectRatio(AspectRatio)
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			[
				CellGridPanel.ToSharedRef()
			]
		]
		+SOverlay::Slot()
		[
			SNew(SBox)
			.MinAspectRatio(AspectRatio)
			.MaxAspectRatio(AspectRatio)
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			[
				ItemGridPanel.ToSharedRef()
			]
		]
	];
}

TSharedRef<SGridPanel> SLimenGridInventory::CreateCellGrid()
{
	TSharedRef<SGridPanel> Root = SNew(SGridPanel);
	
	GridCellWidgets.Empty(InventorySize.X * InventorySize.Y);
	GridCellWidgets.AddDefaulted(InventorySize.X * InventorySize.Y);
	
	for (int Y = 0; Y < InventorySize.Y; ++Y)
	{
		Root->SetRowFill(Y, 1.f);

		for (int X = 0; X < InventorySize.X; ++X)
		{
			Root->SetColumnFill(X, 1.f);
			
			const FIntVector2 CurrentCoordinates(X, Y);

			TSharedRef<SLimenGridCell> CellWidgetInstance = SNew(SLimenGridCell)
				.Coordinates(CurrentCoordinates)
				.GridCellSize(CellSize)
				.CellWidget(CellWidgetClass)
				.WorldContext(InventoryComponent->GetWorld());
			
			Root->AddSlot(X, Y)
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			.ColumnSpan(1)
			.RowSpan(1)
			[
				SNew(SBox)
				.WidthOverride(CellSize.X)
				.HeightOverride(CellSize.Y)
				
				.MinAspectRatio(CellSize.X / CellSize.Y)
				.MaxAspectRatio(CellSize.X / CellSize.Y)

				.HAlign(HAlign_Fill)
				.VAlign(VAlign_Fill)
				[
					CellWidgetInstance
				]
			];
			
			GridCellWidgets[Y * InventorySize.X + X] = CellWidgetInstance.ToSharedPtr();
		}
	}
	
	return Root;
}

TSharedRef<SGridPanel> SLimenGridInventory::CreateItemGrid()
{
	TSharedRef<SGridPanel> Root = SNew(SGridPanel);
	
	TSet<FIntVector2> SkipCoordinates;
	
	GridItemWidgets.Empty(InventorySize.X * InventorySize.Y);
	GridItemWidgets.AddDefaulted(InventorySize.X * InventorySize.Y);

	for (int Y = 0; Y < InventorySize.Y; ++Y)
	{
		Root->SetRowFill(Y, 1.f);

		for (int X = 0; X < InventorySize.X; ++X)
		{
			Root->SetColumnFill(X, 1.f);
			
			const FIntVector2 CurrentCoordinates(X, Y);
			if (SkipCoordinates.Contains(CurrentCoordinates)) { continue; }
			
			TArray<TScriptInterface<ILimenInventoryItem>> CellItems = InventoryComponent.Get()->PeekItems(CurrentCoordinates);
			const FGridInventoryCell* Cell = InventoryComponent->GetCell(CurrentCoordinates);

			TSharedRef<SLimenGridItem> WidgetEntry = SNew(SLimenGridItem)
				.Visibility(CellItems.IsEmpty() ? EVisibility::Hidden : EVisibility::Visible)
				.GridCell(Cell)
				.BoundInventoryComponent(InventoryComponent.Get())
				.Coordinates(CurrentCoordinates)
				.GridCellSize(CellSize)
				.CellWidget(ItemDisplayWidgetClass)
				.DragDropDecoratorWidget(DragDropDecoratorWidget)
				.WorldContext(InventoryComponent->GetWorld());
			
			const FIntVector2& ItemSize = Cell->GetItemSize();
			
			Root->AddSlot(X, Y)
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			.ColumnSpan(ItemSize.X)
			.RowSpan(ItemSize.Y)
			[
				SNew(SBox)
				.WidthOverride(CellSize.X * ItemSize.X)
				.HeightOverride(CellSize.Y * ItemSize.Y)
				
				// .MinAspectRatio(ItemSize.X / ItemSize.Y)
				// .MaxAspectRatio(ItemSize.X / ItemSize.Y)

				.HAlign(HAlign_Fill)
				.VAlign(VAlign_Fill)
				[
					WidgetEntry
				]
			];
			
			for (int ContainerCoordinateX = CurrentCoordinates.X; ContainerCoordinateX < CurrentCoordinates.X + ItemSize.X; ++ContainerCoordinateX)
			{
				for (int ContainerCoordinateY = CurrentCoordinates.Y; ContainerCoordinateY < CurrentCoordinates.Y + ItemSize.Y; ++ContainerCoordinateY)
				{
					SkipCoordinates.Add(FIntVector2(ContainerCoordinateX, ContainerCoordinateY));
				}
			}
		}
	}
	
	return Root;
}


END_SLATE_FUNCTION_BUILD_OPTIMIZATION


ULimenGridInventoryWidget::ULimenGridInventoryWidget() : CellSize(FVector2D(32.f)), RotateItemKey(EKeys::R)
{
	
}

TSharedRef<SWidget> ULimenGridInventoryWidget::RebuildWidget()
{	
	GridInventory = SNew(SLimenGridInventory)
		.CellSize(CellSize)
		.Inventory(GridInventoryComponent.Get())
		.CellWidget(CellWidget)
		.ItemDisplayWidget(ItemDisplayWidget)
		.RotateItemKey(RotateItemKey)
		.DragDropDecoratorWidget(DragDropDecoratorWidget);
	
	TSharedRef<SOverlay> Root = SNew(SOverlay);
	Root->AddSlot()
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		GridInventory.ToSharedRef()
	];
	
	return Root;
}

void ULimenGridInventoryWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	
	GridInventory.Reset();
}

void ULimenGridInventoryWidget::BindInventory(ULimenGridInventoryComponent* InInventory)
{
	GridInventoryComponent = InInventory;
	if (GridInventory.IsValid())
	{
		GridInventory->SetInventory(GridInventoryComponent.Get());
	}
}
