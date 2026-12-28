// Copyright FaceSoftware. All Rights Reserved.


#include "UMG/LimenDraggableWidget.h"

#include "RenderTransform.h"
#include "Blueprint/UserWidget.h"
#include "Slate/SMouseDetector.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Images/SImage.h"


TSharedRef<SWidget> ULimenDraggableWidget::RebuildWidget()
{
	// return Super::RebuildWidget();

	CustomWidgetInstance.Reset();

	TSharedRef<SWidget> WidgetIcon = SNullWidget::NullWidget;
	switch (WidgetType)
	{
	case EDraggableWidgetType::Brush:
		{
			WidgetIcon = SNew(SImage)
				.Image(&WidgetBrush);
		}
		break;

	case EDraggableWidgetType::CustomWidget:
		{
			if (!CustomWidget || CustomWidget->HasAnyClassFlags(CLASS_Abstract)) { break; }
			
			// Also assigns the player context and initializes the instance
			if (UUserWidget* NewWidget = UUserWidget::CreateWidgetInstance(*this, CustomWidget, NAME_None))
			{
				CustomWidgetInstance = TStrongObjectPtr(NewWidget);
				WidgetIcon = CustomWidgetInstance->TakeWidget();
			}
		}
		break;

	default:
		break;
	}

	MouseDetector = SNew(SMouseDetector)
		.OnMouseButtonDown_UObject(this, &ThisClass::MouseDown)
		.OnMouseButtonUp_UObject(this, &ThisClass::MouseUp)
		.OnMouseMove_UObject(this, &ThisClass::MouseMove);

	TSharedRef<SOverlay> Root = SNew(SOverlay);
	Root->AddSlot()
	.HAlign(HorizontalAlignment)
	.VAlign(VerticalAlignment)
	[
		WidgetIcon
	];
	Root->AddSlot()
	.HAlign(HAlign_Fill)
	.VAlign(VAlign_Fill)
	[
		MouseDetector.ToSharedRef()
	];

	return Root;
}

void ULimenDraggableWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);

	CustomWidgetInstance.Reset();
	MouseDetector.Reset();
}

FReply ULimenDraggableWidget::MouseDown(const FGeometry& InGeometry, const FPointerEvent& MouseEvent)
{
	const TSharedRef<SWidget> MouseDetectorRef = MouseDetector.ToSharedRef();
	return FReply::Handled().CaptureMouse(MouseDetectorRef).DetectDrag(MouseDetectorRef, MouseEvent.GetEffectingButton());
}

FReply ULimenDraggableWidget::MouseUp(const FGeometry& InGeometry, const FPointerEvent& MouseEvent)
{
	return FReply::Handled().ReleaseMouseCapture();
}

FReply ULimenDraggableWidget::MouseMove(const FGeometry& InGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
	{
		SetRenderTranslation(GetRenderTransform().Translation + MouseEvent.GetCursorDelta());

		return FReply::Handled();
	}

	return FReply::Unhandled();
}