// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Blueprint/UserWidget.h"
#include "LimenDraggableWidget.generated.h"


class SMouseDetector;

UENUM()
enum class EDraggableWidgetType : uint8
{
	/** Render configured content as a brush. */
	Brush,
	/** Instantiate and render a user widget. */
	CustomWidget,
};

/** UMG widget that supports pointer-driven dragging of its configured content. */
UCLASS()
class LIMENWIDGETS_API ULimenDraggableWidget : public UWidget
{
	GENERATED_BODY()

public:

protected:
	/** Selects whether the content is rendered as a brush or custom widget. */
	UPROPERTY(EditAnywhere, Category="Draggable Widget")
	EDraggableWidgetType WidgetType;
	/** Widget class instantiated when using custom-widget content. */
	UPROPERTY(EditAnywhere, Category="Draggable Widget", meta=(EditCondition="WidgetType==EDraggableWidgetType::CustomWidget"))
	TSubclassOf<UUserWidget> CustomWidget;
	/** Brush rendered when brush content is selected. */
	UPROPERTY(EditAnywhere, Category="Draggable Widget", meta=(EditCondition="WidgetType==EDraggableWidgetType::Brush"))
	FSlateBrush WidgetBrush;
	/** Horizontal alignment of the draggable content. */
	UPROPERTY(EditAnywhere, Category="Draggable Widget")
	TEnumAsByte<EHorizontalAlignment> HorizontalAlignment;
	/** Vertical alignment of the draggable content. */
	UPROPERTY(EditAnywhere, Category="Draggable Widget")
	TEnumAsByte<EVerticalAlignment> VerticalAlignment;

	/** Builds the Slate representation and mouse detector. */
	virtual TSharedRef<SWidget> RebuildWidget() override;
	/** Releases Slate resources owned by this widget. */
	virtual void ReleaseSlateResources(const bool bReleaseChildren) override;

	/** Handles the initial pointer press for a drag. */
	virtual FReply MouseDown(const FGeometry& InGeometry, const FPointerEvent& MouseEvent);
	/** Handles pointer release after dragging. */
	virtual FReply MouseUp(const FGeometry& InGeometry, const FPointerEvent& MouseEvent);
	/** Handles pointer movement while dragging. */
	virtual FReply MouseMove(const FGeometry& InGeometry, const FPointerEvent& MouseEvent);

private:
	/** Strong reference to the instantiated custom content widget. */
	TStrongObjectPtr<UUserWidget> CustomWidgetInstance;
	/** Slate detector that forwards pointer events to this widget. */
	TSharedPtr<SMouseDetector> MouseDetector;
};
