// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "LimenGridInventoryWidget.generated.h"


class ULimenDragDropDecoratorWidget;
class FGridEntryDragDropOperation;
class SLimenGridCell;
class ULimenGridItemWidget;
class ILimenInventory;
class SLimenGridItem;
struct FInventoryCellUpdate;
class ULimenGridCellWidget;
class ULimenGridInventoryComponent;
class SLimenGridInventory;




/** Slate view that displays and supports drag-and-drop interaction with a grid inventory. */
class LIMENINTERACTION_API SLimenGridInventory : public SCompoundWidget
{	
	SLATE_DECLARE_WIDGET(SLimenGridInventory, SCompoundWidget)

public:	
	
	/** Arguments used to configure the grid inventory view. */
	SLATE_BEGIN_ARGS(SLimenGridInventory)
	{
	}

	/** Inventory component displayed by this view. */
	SLATE_ARGUMENT(ULimenGridInventoryComponent*, Inventory)
	/** Size of each inventory cell. */
	SLATE_ARGUMENT(FVector2D, CellSize)
	/** Widget class used to display individual cells. */
	SLATE_ARGUMENT(TSubclassOf<ULimenGridCellWidget>, CellWidget)
	/** Widget class used to display inventory items. */
	SLATE_ARGUMENT(TSubclassOf<ULimenGridItemWidget>, ItemDisplayWidget)
	/** Key used to rotate an item during placement. */
	SLATE_ARGUMENT(FKey, RotateItemKey)
	/** Widget class used as the drag-and-drop decorator. */
	SLATE_ARGUMENT(TSubclassOf<ULimenDragDropDecoratorWidget>, DragDropDecoratorWidget)

SLATE_END_ARGS()
	
	/** Creates an unconfigured Slate grid inventory view. */
	SLimenGridInventory();
	/** Builds the view from its Slate arguments. */
	void Construct(const FArguments& InArgs);
	
	/** Changes the inventory component displayed by this view. */
	void SetInventory(ULimenGridInventoryComponent* InInventory);
	
	/** @return Whether this widget can receive keyboard focus. */
	virtual bool SupportsKeyboardFocus() const override;
	/** Handles a drag operation moving over the inventory. */
	virtual FReply OnDragOver(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
	/** Handles dropping an item onto the inventory. */
	virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
	/** Clears drag feedback when the pointer leaves the inventory. */
	virtual void OnDragLeave(const FDragDropEvent& DragDropEvent) override;
	/** Handles keyboard input used by the inventory view. */
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	

private:
	/** Inventory component currently bound to this view. */
	TWeakObjectPtr<ULimenGridInventoryComponent> InventoryComponent;
	
	/** Dimensions of the bound inventory in cells. */
	FIntVector2 InventorySize;
	/** Display size of each inventory cell. */
	FVector2D CellSize;
	
	/** Class used to create cell widgets. */
	TSubclassOf<ULimenGridCellWidget> CellWidgetClass;
	/** Class used to create item display widgets. */
	TSubclassOf<ULimenGridItemWidget> ItemDisplayWidgetClass;
	/** Key that rotates dragged items. */
	FKey RotateItemKey;

	/** Panel containing the inventory cell widgets. */
	TSharedPtr<SGridPanel> CellGridPanel;
	/** Panel containing the item display widgets. */
	TSharedPtr<SGridPanel> ItemGridPanel;
	/** Handle for the bound inventory update delegate. */
	FDelegateHandle InventoryUpdateDelegateHandle;
	/** Cells currently highlighted as a placement preview. */
	TSet<FIntVector2> HighlightedCells;
	
	/** Slate widgets representing inventory cells. */
	TArray<TSharedPtr<SLimenGridCell>> GridCellWidgets;
	/** Slate widgets representing inventory items. */
	TArray<TSharedPtr<SLimenGridItem>> GridItemWidgets;
	
	/** Drag operation currently being handled by the view. */
	TSharedPtr<FGridEntryDragDropOperation> ActiveDragDropOperation;
	
	/** Class used to create drag-and-drop decorators. */
	TSubclassOf<ULimenDragDropDecoratorWidget> DragDropDecoratorWidget;
	
	/** Refreshes the Slate view after the inventory changes. */
	virtual void InventoryUpdate(const TScriptInterface<ILimenInventory>& Inventory);

	/** Converts a screen cursor position to a cell coordinate. */
	FVector2D CursorPositionToCellCoordinate(const FGeometry& MyGeometry, const FVector2D& ScreenCursorPosition) const;
	/** Finds the root cell for the item being dragged, if one is available. */
	TOptional<FVector2D> GetRootCellCoordinates(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) const;
	/** Returns the cells occupied by a dragged item at the given root coordinate. */
	static TSet<FIntVector2> GetPlacementCells(const FIntVector2& RootCell, const FDragDropEvent& DragDropEvent);

	/** Removes all current placement highlighting. */
	void ClearHighlightedCells();

	/** Creates the cell and item panels for the inventory. */
	void CreateInventoryGrid();
	/** Creates the panel containing inventory cells. */
	TSharedRef<SGridPanel> CreateCellGrid();
	/** Creates the panel containing inventory items. */
	TSharedRef<SGridPanel> CreateItemGrid();
};

/** UMG wrapper that exposes a grid inventory view to Blueprints and the editor. */
UCLASS()
class LIMENINTERACTION_API ULimenGridInventoryWidget : public UWidget
{
	GENERATED_BODY()
	
public:
	/** Creates the UMG grid inventory widget. */
	ULimenGridInventoryWidget();
	/** Releases the Slate resources owned by this widget. */
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
	
	/** Binds the grid view to an inventory component. */
	UFUNCTION(BlueprintCallable)
	void BindInventory(ULimenGridInventoryComponent* InInventory);

protected:
	/** Widget class used to display individual cells. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid Inventory")
	TSubclassOf<ULimenGridCellWidget> CellWidget;
	/** Widget class used to display inventory items. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid Inventory")
	TSubclassOf<ULimenGridItemWidget> ItemDisplayWidget;
	/** Widget class used as the drag-and-drop decorator. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid Inventory")
	TSubclassOf<ULimenDragDropDecoratorWidget> DragDropDecoratorWidget;
	/** Size of each inventory cell. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid Inventory")
	FVector2D CellSize;
	/** Key used to rotate an item during placement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid Inventory")
	FKey RotateItemKey;
	
	/** Rebuilds the underlying Slate grid view. */
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	/** Slate grid view owned by this UMG widget. */
	TSharedPtr<SLimenGridInventory> GridInventory;
	/** Inventory component bound to the Slate view. */
	TWeakObjectPtr<ULimenGridInventoryComponent> GridInventoryComponent;
};
