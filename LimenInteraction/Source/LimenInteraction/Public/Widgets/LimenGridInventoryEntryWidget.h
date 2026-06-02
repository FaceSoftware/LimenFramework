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
enum class EGridCellHighlightCase : uint8
{
	None,
	InvalidPlacement,
	ValidPlacement,
};

USTRUCT(BlueprintType)
struct FItemGridCellWidgetData
{
	GENERATED_BODY()
	
	FItemGridCellWidgetData();
	
	UPROPERTY(BlueprintReadOnly)
	int32 StackNumber;
	UPROPERTY(BlueprintReadOnly)
	TArray<TScriptInterface<ILimenInventoryItem>> Items;
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ULimenGridInventoryComponent> Inventory;
	UPROPERTY(BlueprintReadOnly)
	bool bIsRotated;
};


UCLASS()
class LIMENINTERACTION_API ULimenGridCellWidget : public ULimenWidget
{
	GENERATED_BODY()
	
public:
	virtual void SetPlacementHighlightCase(EGridCellHighlightCase NewCase);
	
protected:
	
	UFUNCTION(BlueprintNativeEvent)
	void PlacementHighlightCaseChanged(EGridCellHighlightCase NewCase);
	virtual void PlacementHighlightCaseChanged_Implementation(EGridCellHighlightCase NewCase) {}

private:
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess = true))
	EGridCellHighlightCase CurrentHighlightCase;
};


UCLASS()
class LIMENINTERACTION_API ULimenGridItemWidget : public ULimenWidget
{
	GENERATED_BODY()
	
public:
	virtual void SetCellData(const FItemGridCellWidgetData& InData);
	
protected:
	const FItemGridCellWidgetData& GetCellData() const;
	
	UFUNCTION(BlueprintNativeEvent)
	void CellDataSet(const FItemGridCellWidgetData& InData);
	virtual void CellDataSet_Implementation(const FItemGridCellWidgetData& InData) {}

private:
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess = true))
	FItemGridCellWidgetData CellData;
};


USTRUCT(BlueprintType)
struct FDragDropOperationData
{
	GENERATED_BODY()
	
	FDragDropOperationData() = default;
	
	UPROPERTY(BlueprintReadOnly)
	TArray<TScriptInterface<ILimenInventoryItem>> Items;
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ULimenGridInventoryComponent> Inventory;
	UPROPERTY(BlueprintReadOnly)
	bool bIsRotated;
};


UCLASS(Abstract)
class LIMENINTERACTION_API ULimenDragDropDecoratorWidget : public ULimenWidget
{
	GENERATED_BODY()
	
public:
	virtual void SetOperationData(const FDragDropOperationData& InData);
	
protected:
	const FDragDropOperationData& GetOperationData() const;
	
	UFUNCTION(BlueprintNativeEvent)
	void OperationDataSet(const FDragDropOperationData& InData);
	virtual void OperationDataSet_Implementation(const FDragDropOperationData& InData) {}

private:
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess = true))
	FDragDropOperationData OperationData;
};


class FGridEntryDragDropOperation : public FDragDropOperation
{
public:
	DRAG_DROP_OPERATOR_TYPE(FGridEntryDragDropOperation, FDragDropOperation)

	explicit FGridEntryDragDropOperation(const FIntVector2& Coordinates,
										 const FVector2D& GridCellSize,
										 const FGridInventoryCell* InGridInventoryCell,
										 ULimenGridInventoryComponent* BoundInventoryComponent,
										 bool bRotate,
										 const TSharedPtr<SWidget>& DecoratorWidget);

	virtual void OnDragged(const FDragDropEvent& DragDropEvent) override;
	virtual TSharedPtr<SWidget> GetDefaultDecorator() const override;
	virtual FVector2D GetDecoratorPosition() const override;
	
	
	const FSlateBrush& GetItemBrush() const { return GridCell->GetDefinition()->Icon; }
	FIntVector2 GetCoordinates() const { return Coordinates; }
	FIntVector2 GetItemGridSize() const
	{
		const FIntVector2 ItemSize = GridCell->GetDefinition()->Size;
		return bRotate ? FLimenMath::SwizzleIntVector2(ItemSize) : ItemSize;
	}
	const TArray<TScriptInterface<ILimenInventoryItem>>& GetBoundItems() const { return GridCell->PeekItems(); }
	ULimenGridInventoryComponent* GetBoundInventoryComponent() const { return BoundInventoryComponent.Get(); }
	bool ShouldRotateItem() const { return bRotate; }
	void RotateItem() { bRotate = !bRotate; }
		
private:
	FVector2D CursorPosition;
	FIntVector2 Coordinates;
	FVector2D GridCellSize;
	bool bRotate;
	TSharedPtr<SWidget> DecoratorWidget;

	const FGridInventoryCell* GridCell;
	
	TWeakObjectPtr<ULimenGridInventoryComponent> BoundInventoryComponent;
};


/**
 * 
 */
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
	
	SLimenGridItem();
	void Construct(const FArguments& InArgs);
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	const FGridInventoryCell* GridCell;
	TWeakObjectPtr<ULimenGridInventoryComponent> BoundInventoryComponent;
	
	FIntVector2 Coordinates;
	FVector2D GridCellSize;
	TSubclassOf<ULimenGridItemWidget> ItemWidgetClass;
	TSubclassOf<ULimenGridItemWidget> DragDropDecoratorWidgetClass;
	TStrongObjectPtr<ULimenGridItemWidget> ItemWidgetPtr;
	TWeakObjectPtr<UWorld> WorldContext;
	
	void CreateWidgetInternal();
};


/**
 * 
 */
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
	
	SLimenGridCell() = default;
	void Construct(const FArguments& InArgs);
	
	void RemoveHighlight();
	void SetInvalidPlacementHighlight();
	void SetValidPlacementHighlight();

private:
	FIntVector2 Coordinates;
	FVector2D GridCellSize;
	TSubclassOf<ULimenGridCellWidget> CellWidget;
	TStrongObjectPtr<ULimenGridCellWidget> CellWidgetPtr;
	TWeakObjectPtr<UWorld> WorldContext;
};