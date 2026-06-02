// Copyright FaceSoftware. All rights reserved.


#include "Widgets/LimenGridInventoryEntryWidget.h"

#include "Components/LimenGridInventoryComponent.h"


BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION

FInventoryGridCellData::FInventoryGridCellData()
{
	StackNumber = INDEX_NONE;
	Inventory = nullptr;
}

void ULimenGridCellWidget::SetPlacementHighlightCase(EGridCellHighlightCase NewCase)
{
	PlacementHighlightCaseChanged(NewCase);
}

void ULimenGridItemWidget::SetCellData(const FInventoryGridCellData& InData)
{
	CellData = InData;
	CellDataSet(InData);
}

const FInventoryGridCellData& ULimenGridItemWidget::GetCellData() const
{
	return CellData;
}

FGridEntryDragDropOperation::FGridEntryDragDropOperation(const FIntVector2& Coordinates,
                                                         const FVector2D& GridCellSize,
                                                         const FGridInventoryCell* InGridInventoryCell,
                                                         ULimenGridInventoryComponent* BoundInventoryComponent)
															 : 
														 Coordinates(Coordinates),
														 GridCellSize(GridCellSize),
														 GridCell(InGridInventoryCell),
														 BoundInventoryComponent(BoundInventoryComponent)
{
	bCreateNewWindow = false;
}

void FGridEntryDragDropOperation::OnDragged(const FDragDropEvent& DragDropEvent)
{
	FDragDropOperation::OnDragged(DragDropEvent);
	CursorPosition = DragDropEvent.GetScreenSpacePosition();
}

TSharedPtr<SWidget> FGridEntryDragDropOperation::GetDefaultDecorator() const
{	
	const FVector2D ImageSize = GridCellSize * FVector2D(GridCell->GetDefinition()->Size);
	return SNew(SBox)
		.WidthOverride(ImageSize.X)
		.HeightOverride(ImageSize.Y)
		.RenderOpacity(0.1)
		[
			SNew(SImage).Image(&GetItemBrush())
		];
}

FVector2D FGridEntryDragDropOperation::GetDecoratorPosition() const
{
	const FVector2D ImageSize = GridCellSize * FVector2D(GridCell->GetDefinition()->Size);
	return CursorPosition - ImageSize * 0.5f;
}



///
///
///



SLATE_IMPLEMENT_WIDGET(SLimenGridItem)

void SLimenGridItem::PrivateRegisterAttributes(FSlateAttributeInitializer& AttributeInitializer)
{
}

SLimenGridItem::SLimenGridItem() : GridCell(nullptr)
{
}

void SLimenGridItem::Construct(const FArguments& InArgs)
{	
	GridCell = InArgs._GridCell;

	BoundInventoryComponent = InArgs._BoundInventoryComponent;

	Coordinates = InArgs._Coordinates;
	GridCellSize = InArgs._GridCellSize;
	ItemWidget = InArgs._CellWidget;
	WorldContext = InArgs._WorldContext;
	
	CreateWidgetInternal();
}

FReply SLimenGridItem::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		return FReply::Handled().DetectDrag(SharedThis(this), EKeys::LeftMouseButton);
	}
	
	return FReply::Unhandled();
}

FReply SLimenGridItem::OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (!GridCell) { return FReply::Unhandled(); }
	
	if (GridCell->PeekItems().IsEmpty()) { return FReply::Unhandled(); }
	const TSharedRef Op = MakeShared<FGridEntryDragDropOperation>(Coordinates, GridCellSize, GridCell, BoundInventoryComponent.Get());
	return FReply::Handled().BeginDragDrop(Op);
}

void SLimenGridItem::CreateWidgetInternal()
{	
	if (!ItemWidget) { return; }
	
	ItemWidgetPtr = TStrongObjectPtr(CreateWidget<ULimenGridItemWidget>(WorldContext.Get(), ItemWidget));
	check(ItemWidgetPtr.IsValid())
	
	FInventoryGridCellData Data;
	Data.StackNumber = GridCell ? GridCell->PeekItems().Num() : 0;
	Data.Inventory = BoundInventoryComponent.Get();
	Data.Items = GridCell ? GridCell->PeekItems() : TArray<TScriptInterface<ILimenInventoryItem>>();
	ItemWidgetPtr->SetCellData(Data);
	
	ChildSlot
	.HAlign(HAlign_Fill)
	.VAlign(VAlign_Fill)
	[
		ItemWidgetPtr->TakeWidget()
	];
}



///
///
///



SLATE_IMPLEMENT_WIDGET(SLimenGridCell)

void SLimenGridCell::PrivateRegisterAttributes(FSlateAttributeInitializer& AttributeInitializer)
{
}

void SLimenGridCell::Construct(const FArguments& InArgs)
{
	Coordinates = InArgs._Coordinates;
	GridCellSize = InArgs._GridCellSize;
	CellWidget = InArgs._CellWidget;
	WorldContext = InArgs._WorldContext;
	
	if (CellWidget)
	{
		CellWidgetPtr = TStrongObjectPtr(CreateWidget<ULimenGridCellWidget>(WorldContext.Get(), CellWidget));
		check(CellWidgetPtr.IsValid())
		
		ChildSlot
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			CellWidgetPtr->TakeWidget()
		];
	}
	
}

void SLimenGridCell::RemoveHighlight()
{
	if (CellWidgetPtr.IsValid())
	{
		CellWidgetPtr->SetPlacementHighlightCase(EGridCellHighlightCase::None);
	}
}

void SLimenGridCell::SetInvalidPlacementHighlight()
{
	if (CellWidgetPtr.IsValid())
	{
		CellWidgetPtr->SetPlacementHighlightCase(EGridCellHighlightCase::InvalidPlacement);
	}
}

void SLimenGridCell::SetValidPlacementHighlight()
{
	if (CellWidgetPtr.IsValid())
	{
		CellWidgetPtr->SetPlacementHighlightCase(EGridCellHighlightCase::ValidPlacement);
	}
}


END_SLATE_FUNCTION_BUILD_OPTIMIZATION
