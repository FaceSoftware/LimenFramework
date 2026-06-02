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




class LIMENINTERACTION_API SLimenGridInventory : public SCompoundWidget
{	
	SLATE_DECLARE_WIDGET(SLimenGridInventory, SCompoundWidget)

public:	
	
	SLATE_BEGIN_ARGS(SLimenGridInventory)
	{
	}

	SLATE_ARGUMENT(ULimenGridInventoryComponent*, Inventory)
	SLATE_ARGUMENT(FVector2D, CellSize)
	SLATE_ARGUMENT(TSubclassOf<ULimenGridCellWidget>, CellWidget)
	SLATE_ARGUMENT(TSubclassOf<ULimenGridItemWidget>, ItemDisplayWidget)
	SLATE_ARGUMENT(FKey, RotateItemKey)
	SLATE_ARGUMENT(TSubclassOf<ULimenDragDropDecoratorWidget>, DragDropDecoratorWidget)

SLATE_END_ARGS()
	
	SLimenGridInventory();
	void Construct(const FArguments& InArgs);
	
	void SetInventory(ULimenGridInventoryComponent* InInventory);
	
	virtual bool SupportsKeyboardFocus() const override;
	virtual FReply OnDragOver(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
	virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
	virtual void OnDragLeave(const FDragDropEvent& DragDropEvent) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	

private:
	TWeakObjectPtr<ULimenGridInventoryComponent> InventoryComponent;
	
	FIntVector2 InventorySize;
	FVector2D CellSize;
	
	TSubclassOf<ULimenGridCellWidget> CellWidgetClass;
	TSubclassOf<ULimenGridItemWidget> ItemDisplayWidgetClass;
	FKey RotateItemKey;

	TSharedPtr<SGridPanel> CellGridPanel;
	TSharedPtr<SGridPanel> ItemGridPanel;
	FDelegateHandle InventoryUpdateDelegateHandle;
	TSet<FIntVector2> HighlightedCells;
	
	TArray<TSharedPtr<SLimenGridCell>> GridCellWidgets;
	TArray<TSharedPtr<SLimenGridItem>> GridItemWidgets;
	
	TSharedPtr<FGridEntryDragDropOperation> ActiveDragDropOperation;
	
	TSubclassOf<ULimenDragDropDecoratorWidget> DragDropDecoratorWidget;
	
	virtual void InventoryUpdate(const TScriptInterface<ILimenInventory>& Inventory);
	
	FVector2D CursorPositionToCellCoordinate(const FGeometry& MyGeometry, const FVector2D& ScreenCursorPosition) const;
	TOptional<FVector2D> GetRootCellCoordinates(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) const;
	static TSet<FIntVector2> GetPlacementCells(const FIntVector2& RootCell, const FDragDropEvent& DragDropEvent);
	
	void ClearHighlightedCells();
	
	void CreateInventoryGrid();
	TSharedRef<SGridPanel> CreateCellGrid();
	TSharedRef<SGridPanel> CreateItemGrid();
};

/**
 * 
 */
UCLASS()
class LIMENINTERACTION_API ULimenGridInventoryWidget : public UWidget
{
	GENERATED_BODY()
	
public:
	ULimenGridInventoryWidget();
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
	
	UFUNCTION(BlueprintCallable)
	void BindInventory(ULimenGridInventoryComponent* InInventory);
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid Inventory")
	TSubclassOf<ULimenGridCellWidget> CellWidget;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid Inventory")
	TSubclassOf<ULimenGridItemWidget> ItemDisplayWidget;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid Inventory")
	TSubclassOf<ULimenDragDropDecoratorWidget> DragDropDecoratorWidget;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid Inventory")
	FVector2D CellSize;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid Inventory")
	FKey RotateItemKey;
	
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	TSharedPtr<SLimenGridInventory> GridInventory;
	TWeakObjectPtr<ULimenGridInventoryComponent> GridInventoryComponent;
};
