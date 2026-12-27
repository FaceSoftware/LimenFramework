// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "BlueprintLibraries/LimenMath.h"
#include "Components/LimenGridInventoryComponent.h"
#include "Widgets/LimenWidget.h"
#include "Widgets/SCompoundWidget.h"
#include "LimenGridInventoryEntryWidget.generated.h"


struct FInventoryCellUpdate;
class ULimenGridInventoryComponent;

UENUM(BlueprintType)
/** Visual state used to highlight a grid cell during item placement. */
enum class EGridCellHighlightCase : uint8
{
	None,
	InvalidPlacement,
	ValidPlacement,
};

USTRUCT(BlueprintType)
/** Item stack and layout state supplied to a grid item widget. */
struct FItemGridCellWidgetData
{
	GENERATED_BODY()
	
	/** Initializes empty widget data. */
	FItemGridCellWidgetData();
	
	/** Number of items represented in the cell's stack. */
	UPROPERTY(BlueprintReadOnly)
	int32 StackNumber;
	/** Items contained in the grid cell. */
	UPROPERTY(BlueprintReadOnly)
	TArray<TScriptInterface<ILimenInventoryItem>> Items;
	/** Inventory component that owns the cell. */
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ULimenGridInventoryComponent> Inventory;
	/** Whether the item is displayed rotated. */
	UPROPERTY(BlueprintReadOnly)
	bool bIsRotated;
};


/** Base widget for displaying and highlighting an individual grid cell. */
UCLASS()
class LIMENINTERACTION_API ULimenGridCellWidget : public ULimenWidget
{
	GENERATED_BODY()
	
public:
	/** Sets the current placement highlight state and notifies the widget. */
	virtual void SetPlacementHighlightCase(EGridCellHighlightCase NewCase);
	
protected:
	
	UFUNCTION(BlueprintNativeEvent)
	/** Blueprint event called when the placement highlight state changes. */
	void PlacementHighlightCaseChanged(EGridCellHighlightCase NewCase);
	/** Native default implementation of the highlight-change event. */
	virtual void PlacementHighlightCaseChanged_Implementation(EGridCellHighlightCase NewCase) {}

private:
	/** Current placement highlight state. */
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess = true))
	EGridCellHighlightCase CurrentHighlightCase = EGridCellHighlightCase::None;
};


/** Base widget for displaying an item occupying one or more grid cells. */
UCLASS()
class LIMENINTERACTION_API ULimenGridItemWidget : public ULimenWidget
{
	GENERATED_BODY()
	
public:
	/** Supplies updated cell contents and layout state to this widget. */
	virtual void SetCellData(const FItemGridCellWidgetData& InData);

protected:
	/** Returns the data currently displayed by this widget. */
	const FItemGridCellWidgetData& GetCellData() const;

	UFUNCTION(BlueprintNativeEvent)
	/** Blueprint event called when new cell data is assigned. */
	void CellDataSet(const FItemGridCellWidgetData& InData);
	/** Native default implementation of the cell-data event. */
	virtual void CellDataSet_Implementation(const FItemGridCellWidgetData& InData) {}

private:
	/** Current cell data displayed by this widget. */
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess = true))
	FItemGridCellWidgetData CellData;
};


USTRUCT(BlueprintType)
/** Grid cell and inventory context carried by a drag-and-drop operation. */
struct FDragDropOperationData
{
	GENERATED_BODY()
	
	/** Creates empty operation data. */
	FDragDropOperationData() = default;
	
	/** Cell being dragged or acted upon. */
	UPROPERTY(BlueprintReadOnly)
	FGridInventoryCell GridCell;
	/** Inventory that owns the dragged cell. */
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ULimenGridInventoryComponent> Inventory;
};


/** Abstract widget used as the visual decorator for grid drag-and-drop. */
UCLASS(Abstract)
class LIMENINTERACTION_API ULimenDragDropDecoratorWidget : public ULimenWidget
{
	GENERATED_BODY()
	
public:
	/** Supplies operation data to the decorator and notifies the widget. */
	virtual void SetOperationData(const FDragDropOperationData& InData);

protected:
	/** Returns the operation data currently shown by the decorator. */
	const FDragDropOperationData& GetOperationData() const;

	UFUNCTION(BlueprintNativeEvent)
	/** Blueprint event called when operation data is assigned. */
	void OperationDataSet(const FDragDropOperationData& InData);
	/** Native default implementation of the operation-data event. */
	virtual void OperationDataSet_Implementation(const FDragDropOperationData& InData) {}

private:
	/** Data describing the current drag-and-drop operation. */
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess = true))
	FDragDropOperationData OperationData;
};


/** Drag-and-drop operation for moving or rotating an item in a grid inventory. */
class FGridEntryDragDropOperation : public FDragDropOperation
{
public:
	DRAG_DROP_OPERATOR_TYPE(FGridEntryDragDropOperation, FDragDropOperation)

	/** Creates an operation for a grid entry and its visual decorator. */
	explicit FGridEntryDragDropOperation(const FIntVector2& Coordinates,
										 const FVector2D& GridCellSize,
										 const FGridInventoryCell* InGridInventoryCell,
										 ULimenGridInventoryComponent* BoundInventoryComponent,
										 bool bRotate,
										 ULimenDragDropDecoratorWidget* DecoratorWidget);

	/** Updates the decorator position while the pointer is dragging. */
	virtual void OnDragged(const FDragDropEvent& DragDropEvent) override;
	/** Returns the configured drag decorator widget. */
	virtual TSharedPtr<SWidget> GetDefaultDecorator() const override;
	/** Returns the decorator's current screen position. */
	virtual FVector2D GetDecoratorPosition() const override;
	
	/** Returns the brush for the dragged item. */
	const FSlateBrush& GetItemBrush() const { return GridCell->GetDefinition()->Icon; }
	/** Returns the grid coordinates of the dragged entry. */
	FIntVector2 GetCoordinates() const { return Coordinates; }
	/** Returns the item dimensions, accounting for the current rotation. */
	FIntVector2 GetItemGridSize() const
	{
		const FIntVector2 ItemSize = GridCell->GetDefinition()->Size;
		return bRotate ? Limen::Math::SwizzleIntVector2(ItemSize) : ItemSize;
	}
	/** Returns the items represented by the dragged cell. */
	const TArray<TScriptInterface<ILimenInventoryItem>>& GetBoundItems() const { return GridCell->PeekItems(); }
	/** Returns the inventory component owning the dragged cell. */
	ULimenGridInventoryComponent* GetBoundInventoryComponent() const { return BoundInventoryComponent.Get(); }
	/** Returns whether the item is currently rotated. */
	bool ShouldRotateItem() const { return bRotate; }
	/** Toggles the item's rotation state. */
	void RotateItem() { bRotate = !bRotate; }
		
private:
	/** Current cursor position used to place the decorator. */
	FVector2D CursorPosition;
	/** Grid coordinates of the dragged entry. */
	FIntVector2 Coordinates;
	/** Pixel dimensions of a grid cell. */
	FVector2D GridCellSize;
	/** Whether the dragged item is rotated. */
	bool bRotate;
	/** Strong reference to the drag decorator widget. */
	TStrongObjectPtr<ULimenDragDropDecoratorWidget> DecoratorWidget;

	/** Cell being moved by this operation. */
	const FGridInventoryCell* GridCell;
	/** Inventory component that owns the moved cell. */
	TWeakObjectPtr<ULimenGridInventoryComponent> BoundInventoryComponent;
};


/** Slate widget that displays an item entry and handles drag interactions. */
class LIMENINTERACTION_API SLimenGridItem : public SCompoundWidget
{	
	SLATE_DECLARE_WIDGET(SLimenGridItem, SCompoundWidget)

public:	
	SLATE_BEGIN_ARGS(SLimenGridItem)
		{
		}

		SLATE_ARGUMENT(ULimenGridInventoryComponent*, BoundInventoryComponent)

		SLATE_ARGUMENT(const FGridInventoryCell*, GridCell)
		SLATE_ARGUMENT(FIntVector2, Coordinates)
		SLATE_ARGUMENT(FVector2D, GridCellSize)

		SLATE_ARGUMENT(TSubclassOf<ULimenGridItemWidget>, CellWidget)
		SLATE_ARGUMENT(TSubclassOf<ULimenDragDropDecoratorWidget>, DragDropDecoratorWidget)
		SLATE_ARGUMENT(TWeakObjectPtr<UWorld>, WorldContext)

	SLATE_END_ARGS()
	
	/** Constructs an uninitialized grid item widget. */
	SLimenGridItem();
	/** Builds the widget from its Slate arguments. */
	void Construct(const FArguments& InArgs);
	/** Handles mouse input that may begin an item drag. */
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	/** Creates a drag operation when a drag gesture is detected. */
	virtual FReply OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	/** Cell represented by this widget. */
	const FGridInventoryCell* GridCell;
	/** Inventory component that owns the cell. */
	TWeakObjectPtr<ULimenGridInventoryComponent> BoundInventoryComponent;
	/** Grid coordinates of the represented cell. */
	FIntVector2 Coordinates;
	/** Pixel dimensions of one grid cell. */
	FVector2D GridCellSize;
	/** Class used to create the item display widget. */
	TSubclassOf<ULimenGridItemWidget> ItemWidgetClass;
	/** Class used to create the drag decorator widget. */
	TSubclassOf<ULimenDragDropDecoratorWidget> DragDropDecoratorWidgetClass;
	/** Strong reference keeping the item widget alive. */
	TStrongObjectPtr<ULimenGridItemWidget> ItemWidgetPtr;
	/** World used as context when creating widgets. */
	TWeakObjectPtr<UWorld> WorldContext;
	/** Creates and initializes the item display widget. */
	void CreateWidgetInternal();
};


/** Slate widget that renders and highlights an individual grid cell. */
class LIMENINTERACTION_API SLimenGridCell : public SCompoundWidget
{	
	SLATE_DECLARE_WIDGET(SLimenGridCell, SCompoundWidget)

public:	
	SLATE_BEGIN_ARGS(SLimenGridCell)
		{
		}
		
		SLATE_ARGUMENT(FIntVector2, Coordinates)
		SLATE_ARGUMENT(FVector2D, GridCellSize)
		SLATE_ARGUMENT(TSubclassOf<ULimenGridCellWidget>, CellWidget)
		SLATE_ARGUMENT(TWeakObjectPtr<UWorld>, WorldContext)

	SLATE_END_ARGS()
	
	/** Constructs an uninitialized grid cell widget. */
	SLimenGridCell() = default;
	/** Builds the widget from its Slate arguments. */
	void Construct(const FArguments& InArgs);
	/** Removes any active placement highlight. */
	void RemoveHighlight();
	/** Shows that the current placement is invalid. */
	void SetInvalidPlacementHighlight();
	/** Shows that the current placement is valid. */
	void SetValidPlacementHighlight();

private:
	/** Grid coordinates represented by this widget. */
	FIntVector2 Coordinates;
	/** Pixel dimensions of one grid cell. */
	FVector2D GridCellSize;
	/** Class used to create the cell's content widget. */
	TSubclassOf<ULimenGridCellWidget> CellWidget;
	/** Strong reference keeping the cell widget alive. */
	TStrongObjectPtr<ULimenGridCellWidget> CellWidgetPtr;
	/** World used as context when creating widgets. */
	TWeakObjectPtr<UWorld> WorldContext;
};