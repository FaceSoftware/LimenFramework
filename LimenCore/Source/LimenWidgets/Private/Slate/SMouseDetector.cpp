// Copyright © 2024 FaceSoftware. All rights reserved.


#include "Slate/SMouseDetector.h"

#include "SlateOptMacros.h"


/** Initializes mouse and keyboard interaction handlers. */
SMouseDetector::SMouseDetector() : SCompoundWidget(), bIsFocusable(false)
{
}

/** Binds the handlers supplied by the widget arguments. */
void SMouseDetector::Construct(const FArguments& InArgs)
{
	if (InArgs._OnMouseButtonDown.IsBound())
	{
		SetOnMouseButtonDown(InArgs._OnMouseButtonDown);
	}

	if (InArgs._OnMouseButtonUp.IsBound())
	{
		SetOnMouseButtonUp(InArgs._OnMouseButtonUp);
	}

	if (InArgs._OnMouseMove.IsBound())
	{
		SetOnMouseMove(InArgs._OnMouseMove);
	}

	if (InArgs._OnMouseDoubleClick.IsBound())
	{
		SetOnMouseDoubleClick(InArgs._OnMouseDoubleClick);
	}

	if (InArgs._OnMouseHover.IsBound())
	{
		SetOnMouseEnter(InArgs._OnMouseHover);
	}

	if (InArgs._OnMouseUnHover.IsBound())
	{
		SetOnMouseLeave(InArgs._OnMouseUnHover);
	}

	if (InArgs._OnMouseDrag.IsBound())
	{
		MouseDragHandler = InArgs._OnMouseDrag;
	}

	if (InArgs._OnDragOver.IsBound())
	{
		DragOverHandler = InArgs._OnDragOver;
	}

	if (InArgs._OnDrop.IsBound())
	{
		DropHandler = InArgs._OnDrop;
	}

	if (InArgs._OnKeyDown.IsBound())
	{
		KeyDownHandler = InArgs._OnKeyDown;
	}
	
	bCanSupportFocus = bIsFocusable = InArgs._bIsFocusable;

	ChildSlot
	.HAlign(HAlign_Fill)
	.VAlign(VAlign_Fill)
	.Padding(FMargin(0.f));
}

/** Routes drag detection to the bound handler, falling back to the base widget. */
FReply SMouseDetector::OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	FReply HandlerReply = FReply::Unhandled();
	if (MouseDragHandler.IsBound())
	{
		HandlerReply = MouseDragHandler.Execute(MyGeometry, MouseEvent);
	}

	return HandlerReply.IsEventHandled() ? HandlerReply : SCompoundWidget::OnDragDetected(MyGeometry, MouseEvent);
}

/** Routes drag-over events to the bound handler, falling back to the base widget. */
FReply SMouseDetector::OnDragOver(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent)
{
	FReply HandlerReply = FReply::Unhandled();
	if (DragOverHandler.IsBound())
	{
		HandlerReply = DragOverHandler.Execute(MyGeometry, DragDropEvent);
	}
	return HandlerReply.IsEventHandled() ? HandlerReply : SCompoundWidget::OnDragOver(MyGeometry, DragDropEvent);
}

/** Routes drop events to the bound handler, falling back to the base widget. */
FReply SMouseDetector::OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent)
{
	FReply HandlerReply = FReply::Unhandled();
	if (DropHandler.IsBound())
	{
		HandlerReply = DropHandler.Execute(MyGeometry, DragDropEvent);
	}
	return HandlerReply.IsEventHandled() ? HandlerReply : SCompoundWidget::OnDragOver(MyGeometry, DragDropEvent);
}

/** Routes key-down events to the bound handler, falling back to the base widget. */
FReply SMouseDetector::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	FReply HandlerReply = FReply::Unhandled();
	if (KeyDownHandler.IsBound())
	{
		HandlerReply = KeyDownHandler.Execute(MyGeometry, InKeyEvent);
	}
	return HandlerReply.IsEventHandled() ? HandlerReply : SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

/** Returns whether this widget accepts keyboard focus. */
bool SMouseDetector::SupportsKeyboardFocus() const
{
	return bIsFocusable;
}
