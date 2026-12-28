// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/SlateDelegates.h"
#include "Widgets/SCompoundWidget.h"


class UMaterialInterface;
class SImage;
class SButton;
class STextBlock;

namespace ETextJustify
{
	enum Type : int;
}

/**
 * Represents a custom button class with specific styling and behavior.
 */
class LIMENWIDGETS_API SLimenButton : public SCompoundWidget
{
public:
	/** Notifies listeners when the button's selected state changes. */
	DECLARE_DELEGATE_OneParam(FOnSelect, const bool /* bIsSelected */)
	
	/** Creates an unconstructed button widget. */
	SLimenButton();
	
	SLATE_BEGIN_ARGS(SLimenButton)
		{
		}
		
		/** Invoked when the button is clicked. */
		SLATE_EVENT(FOnClicked, OnClicked)
		/** Invoked when the button is double-clicked. */
		SLATE_EVENT(FOnClicked, OnDoubleClicked)
		/** Invoked when the button is pressed or released. */
		SLATE_EVENT(FSimpleDelegate, OnPressed)
		/** Invoked when the button is released. */
		SLATE_EVENT(FSimpleDelegate, OnReleased)
		/** Invoked when the pointer enters or leaves the button. */
		SLATE_EVENT(FSimpleDelegate, OnHovered)
		SLATE_EVENT(FSimpleDelegate, OnUnhovered)
		/** Invoked when keyboard focus enters or leaves the button. */
		SLATE_EVENT(FSimpleDelegate, OnReceivedFocus)
		/** Invoked when keyboard focus leaves the button. */
		SLATE_EVENT(FSimpleDelegate, OnLostFocus)
		/** Receives drag detection, enter, leave, over, and drop events. */
		SLATE_EVENT(FOnDragDetected, OnSlateButtonDragDetected)
		/** Receives the drag-enter event. */
		SLATE_EVENT(FOnDragEnter, OnSlateButtonDragEnter)
		/** Receives the drag-leave event. */
		SLATE_EVENT(FOnDragLeave, OnSlateButtonDragLeave)
		/** Receives the drag-over event. */
		SLATE_EVENT(FOnDragOver, OnSlateButtonDragOver)
		/** Receives the drop event. */
		SLATE_EVENT(FOnDrop, OnSlateButtonDrop)
		/** Invoked when selection state changes. */
		SLATE_EVENT(FOnSelect, OnSelectedStateChange)

		/** Supplies the normal and selected button appearances. */
		SLATE_ATTRIBUTE(const FButtonStyle*, ButtonStyle)
		/** Supplies the appearance used while the button is selected. */
		SLATE_ATTRIBUTE(const FButtonStyle*, ButtonSelectedStyle);
		/** Controls focus support and the displayed button label and typography. */
		SLATE_ATTRIBUTE(bool, bIsFocusable)
		/** Text displayed by the button. */
		SLATE_ATTRIBUTE(FText, Text)
		/** Horizontal alignment of the button label. */
		SLATE_ATTRIBUTE(EHorizontalAlignment, TextHorizontalAlignment)
		/** Vertical alignment of the button label. */
		SLATE_ATTRIBUTE(EVerticalAlignment, TextVerticalAlignment)
		/** Font used for the button label. */
		SLATE_ATTRIBUTE(FSlateFontInfo, Font)
		/** Color of the button label. */
		SLATE_ATTRIBUTE(FSlateColor, TextColor)
		/** Padding around the button label. */
		SLATE_ATTRIBUTE(FMargin, TextMargin)
		/** Justification of the button label. */
		SLATE_ATTRIBUTE(ETextJustify::Type, TextJustification)

		/** Configures the optional icon and its visibility and padding. */
		SLATE_ATTRIBUTE(bool, bUseIcon);
		/** Shows the icon only while hovered or selected. */
		SLATE_ATTRIBUTE(bool, bOnlyShowIconOnHoverOrSelected);
		/** Brush used to draw the optional icon. */
		SLATE_ATTRIBUTE(const FSlateBrush*, IconBrush);
		/** Padding around the optional icon. */
		SLATE_ATTRIBUTE(FMargin, IconMargin);

		
		/** Enables the material effect on pointer hover. */
		SLATE_ATTRIBUTE(bool, bUseEffectOnHover)
		/** Enables the material effect on click. */
		SLATE_ATTRIBUTE(bool, bUseEffectOnClick)
		/** Material texture parameter used by the effect. */
		SLATE_ATTRIBUTE(FName, TextureParameter)
		/** Material toggle parameter used by the effect. */
		SLATE_ATTRIBUTE(FName, ToggleParameter);
		/** Material applied for the effect. */
		SLATE_ATTRIBUTE(TWeakObjectPtr<UMaterialInterface>, EffectMaterial);
		/** Configures hover/click material effects and their duration. */
		SLATE_ATTRIBUTE(float, EffectDurationSeconds);

		/** Identifies this button to its owner. */
		SLATE_ARGUMENT(FName, ButtonId)


	SLATE_END_ARGS()

	/** Constructs this widget with InArgs */
	void Construct(const FArguments& InArgs);
	
	/** Returns whether this button can receive keyboard focus. */
	virtual bool SupportsKeyboardFocus() const override;
	/** Handles focus reception and notifies the configured delegate. */
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	/** Handles primary pointer presses. */
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	/** Handles pointer double-clicks. */
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& InMyGeometry, const FPointerEvent& InMouseEvent) override;
	/** Handles pointer entry and exit. */
	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	/** Handles pointer exit from the button. */
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	
	/** Replaces the displayed label. */
	virtual void SetButtonText(const FText& NewText);
	/** Replaces the button's visual style. */
	virtual void SetButtonStyle(const FButtonStyle* NewStyle);
	/** Replaces the label font. */
	virtual void SetButtonFont(const FSlateFontInfo& NewFont);
	/** Returns the configured identifier. */
	const FName& GetButtonId() const;
	/** Returns the current label text. */
	const FText& GetButtonText() const;
	/** Sets whether this button is selected. */
	void SetButtonSelectedState(const bool bSelected);
	/** Returns whether this button is selected. */
	bool IsButtonSelected() const;
	
protected:
	/** Whether keyboard focus is enabled for this button. */
	bool bIsFocusable;
	
private:
	/** Text label rendered inside the button. */
	TSharedPtr<STextBlock> TextBlock;
	/** Underlying Slate button control. */
	TSharedPtr<SButton> Button;
	/** Optional icon image. */
	TSharedPtr<SImage> Icon;
	/** Retainer used to apply material effects. */
	TSharedPtr<SRetainerWidget> Retainer;
	
	/** Identifier assigned to this button. */
	FName ButtonId;
	/** Whether the icon is limited to hover or selected states. */
	bool bOnlyShowIconOnHoverOrSelected;
	/** Whether this button is currently selected. */
	bool bIsSelected;
	/** Whether hover effects are enabled. */
	bool bUseEffectOnHover;
	/** Whether click effects are enabled. */
	bool bUseEffectOnClick;
	/** Duration of the material effect in seconds. */
	float EffectDurationSeconds;
	/** Material parameter that toggles the effect. */
	FName ToggleParameter;
	
	/** Style used in the normal state. */
	const FButtonStyle* ButtonStyle;
	/** Style used in the selected state. */
	const FButtonStyle* ButtonSelectedStyle;
	
	/** Delegate notified when selected state changes. */
	FOnSelect SelectedStateChangedHandler;
	
	/** Active timer for the material effect. */
	TSharedPtr<FActiveTimerHandle> EffectTimerHandle;

	/** Delegate invoked for a double-click. */
	FOnClicked OnDoubleClicked;
	
	/** Starts the configured material effect. */
	bool StartEffect();
	/** Stops the configured material effect. */
	void StopEffect();
	/** Completes a timed material effect. */
	EActiveTimerReturnType EffectEnd(double InCurrentTime, float InDeltaTime);
};
