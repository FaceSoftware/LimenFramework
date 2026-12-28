// Copyright FaceSoftware. All rights reserved.


#include "Widgets/LimenGridInventoryEntryWidget.h"

#include "Components/LimenGridInventoryComponent.h"


BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION

FItemGridCellWidgetData::FItemGridCellWidgetData() : StackNumber(INDEX_NONE), Inventory(nullptr), bIsRotated(false)
{
}

void ULimenGridCellWidget::SetPlacementHighlightCase(EGridCellHighlightCase NewCase)
{
	CurrentHighlightCase = NewCase;
	PlacementHighlightCaseChanged(NewCase);
}

void ULimenGridItemWidget::SetCellData(const FItemGridCellWidgetData& InData)
{
	CellData = InData;
	CellDataSet(InData);
}

const FItemGridCellWidgetData& ULimenGridItemWidget::GetCellData() const
{
	return CellData;
}



///
///
///



void ULimenDragDropDecoratorWidget::SetOperationData(const FDragDropOperationData& InData)
{
	OperationData = InData;
	OperationDataSet(InData);
}

const FDragDropOperationData& ULimenDragDropDecoratorWidget::GetOperationData() const
{
	return OperationData;
}


///
///
///



FGridEntryDragDropOperation::FGridEntryDragDropOperation(const FIntVector2& Coordinates,
                                                         const FVector2D& GridCellSize,
                                                         const FGridInventoryCell* InGridInventoryCell,
                                                         ULimenGridInventoryComponent* BoundInventoryComponent,
                                                         const bool bRotate,
                                                         ULimenDragDropDecoratorWidget* InDecoratorWidget)
															 : 
														 Coordinates(Coordinates),
														 GridCellSize(GridCellSize),
														 bRotate(bRotate),
														 GridCell(InGridInventoryCell),
														 BoundInventoryComponent(BoundInventoryComponent)
{
	bCreateNewWindow = false;
	if (InDecoratorWidget)
	{
		DecoratorWidget = TStrongObjectPtr(InDecoratorWidget);
	}
}

void FGridEntryDragDropOperation::OnDragged(const FDragDropEvent& DragDropEvent)
{
	FDragDropOperation::OnDragged(DragDropEvent);
	CursorPosition = DragDropEvent.GetScreenSpacePosition();
}

TSharedPtr<SWidget> FGridEntryDragDropOperation::GetDefaultDecorator() const
{	
	FVector2D ImageSize = GridCellSize * FVector2D(GridCell->GetDefinition()->Size);
	if (bRotate) { ImageSize = Limen::Math::SwizzleVector2(ImageSize); }
	
	return SNew(SBox)
		.WidthOverride(ImageSize.X)
		.HeightOverride(ImageSize.Y)
		.RenderOpacity(0.5)
		[
			DecoratorWidget.IsValid() ? DecoratorWidget->TakeWidget() : SNew(SImage).Image(&GetItemBrush())
		];
}

FVector2D FGridEntryDragDropOperation::GetDecoratorPosition() const
{
	FVector2D ImageSize = GridCellSize * FVector2D(GridCell->GetDefinition()->Size);
	if (bRotate) { ImageSize = Limen::Math::SwizzleVector2(ImageSize); }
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
	ItemWidgetClass = InArgs._CellWidget;
	DragDropDecoratorWidgetClass = InArgs._DragDropDecoratorWidget;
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
	// The drag operation and its decorator read the footprint and icon from the definition.
	if (!GridCell->GetDefinition() || !GridCell->GetDefinition()->Class) { return FReply::Unhandled(); }
	
	ULimenDragDropDecoratorWidget* DecoratorWidget = nullptr;
	if (DragDropDecoratorWidgetClass)
	{
		DecoratorWidget = CreateWidget<ULimenDragDropDecoratorWidget>(WorldContext.Get(), DragDropDecoratorWidgetClass);
		if (DecoratorWidget)
		{
			FDragDropOperationData Data;
			Data.Inventory = BoundInventoryComponent.Get();
			Data.GridCell = *GridCell;
			DecoratorWidget->SetOperationData(Data);
		}
	}
	
	const TSharedRef Op = MakeShared<FGridEntryDragDropOperation>(Coordinates, GridCellSize, GridCell, BoundInventoryComponent.Get(), GridCell->IsItemRotated(), DecoratorWidget);
	return FReply::Handled().BeginDragDrop(Op);
}

void SLimenGridItem::CreateWidgetInternal()
{	
	if (!ItemWidgetClass) { return; }
	
	ItemWidgetPtr = TStrongObjectPtr(CreateWidget<ULimenGridItemWidget>(WorldContext.Get(), ItemWidgetClass));
	check(ItemWidgetPtr.IsValid())
	
	FItemGridCellWidgetData Data;
	Data.StackNumber = GridCell ? GridCell->PeekItems().Num() : 0;
	Data.Inventory = BoundInventoryComponent.Get();
	Data.Items = GridCell ? GridCell->PeekItems() : TArray<TScriptInterface<ILimenInventoryItem>>();
	Data.bIsRotated = GridCell ? GridCell->IsItemRotated() : false;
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
