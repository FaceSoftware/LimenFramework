// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"


/** Slate widget that forwards pointer, drag/drop, and keyboard events to delegates. */
class LIMENWIDGETS_API SMouseDetector : public SCompoundWidget
{
public:
	/** Handles drag/drop events and returns the resulting reply. */
	DECLARE_DELEGATE_RetVal_TwoParams(FReply, FDragDropEventHandler, const FGeometry&, const FDragDropEvent&);
	/** Handles key presses and returns the resulting reply. */
	DECLARE_DELEGATE_RetVal_TwoParams(FReply, FKeyDownEventHandler, const FGeometry&, const FKeyEvent&);
	
	/** Creates an unconstructed mouse detector. */
	SMouseDetector();
	
	SLATE_BEGIN_ARGS(SMouseDetector)
	{
	}
		
		/** Receives pointer button, movement, double-click, and drag events. */
		SLATE_EVENT( FPointerEventHandler, OnMouseButtonDown )
		/** Receives pointer button-release events. */
		SLATE_EVENT( FPointerEventHandler, OnMouseButtonUp )
		/** Receives pointer movement events. */
		SLATE_EVENT( FPointerEventHandler, OnMouseMove )
		/** Receives pointer double-click events. */
		SLATE_EVENT( FPointerEventHandler, OnMouseDoubleClick )
		/** Receives pointer drag events. */
		SLATE_EVENT( FPointerEventHandler, OnMouseDrag )
		/** Receives pointer hover and unhover events without handling the reply. */
		SLATE_EVENT( FNoReplyPointerEventHandler, OnMouseHover )
		SLATE_EVENT( FSimpleNoReplyPointerEventHandler, OnMouseUnHover )
		/** Receives drag-over, drop, and key-down events. */
		SLATE_EVENT( FDragDropEventHandler, OnDragOver )
		/** Receives drop events. */
		SLATE_EVENT( FDragDropEventHandler, OnDrop )
		/** Receives key-down events. */
		SLATE_EVENT( FKeyDownEventHandler, OnKeyDown )

		/** Determines whether this widget can receive keyboard focus. */
		SLATE_ARGUMENT(bool, bIsFocusable)

	SLATE_END_ARGS()

	/** Constructs this widget with InArgs */
	void Construct(const FArguments& InArgs);

	/** Forwards drag detection to the configured handler. */
	virtual FReply OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	/** Forwards drag-over and drop events to their handlers. */
	virtual FReply OnDragOver(const FGeometry& MyGeometry, const FDragDropEvent& MouseEvent) override;
	/** Forwards drop events to the configured handler. */
	virtual FReply OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent) override;
	/** Forwards key presses to the configured handler. */
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	
	/** Reports whether the detector can receive keyboard focus. */
	virtual bool SupportsKeyboardFocus() const override;
	
protected:
private:
	/** Whether this widget can receive keyboard focus. */
	bool bIsFocusable;
	/** Handler for pointer drag events. */
	FPointerEventHandler MouseDragHandler;
	/** Handler for drag-over events. */
	FDragDropEventHandler DragOverHandler;
	/** Handler for drop events. */
	FDragDropEventHandler DropHandler;
	/** Handler for key-down events. */
	FKeyDownEventHandler KeyDownHandler;
};
