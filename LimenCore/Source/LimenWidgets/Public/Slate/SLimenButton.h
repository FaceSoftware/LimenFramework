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
	DECLARE_DELEGATE_OneParam(FOnSelect, const bool /* bIsSelected */)
	
	SLimenButton();
	
	SLATE_BEGIN_ARGS(SLimenButton)
		{
		}
		
		SLATE_EVENT(FOnClicked, OnClicked)
		SLATE_EVENT(FOnClicked, OnDoubleClicked)
		SLATE_EVENT(FSimpleDelegate, OnPressed)
		SLATE_EVENT(FSimpleDelegate, OnReleased)
		SLATE_EVENT(FSimpleDelegate, OnHovered)
		SLATE_EVENT(FSimpleDelegate, OnUnhovered)
		SLATE_EVENT(FSimpleDelegate, OnReceivedFocus)
		SLATE_EVENT(FSimpleDelegate, OnLostFocus)
		SLATE_EVENT(FOnDragDetected, OnSlateButtonDragDetected)
		SLATE_EVENT(FOnDragEnter, OnSlateButtonDragEnter)
		SLATE_EVENT(FOnDragLeave, OnSlateButtonDragLeave)
		SLATE_EVENT(FOnDragOver, OnSlateButtonDragOver)
		SLATE_EVENT(FOnDrop, OnSlateButtonDrop)
		SLATE_EVENT(FOnSelect, OnSelectedStateChange)

		SLATE_ATTRIBUTE(const FButtonStyle*, ButtonStyle)
		SLATE_ATTRIBUTE(const FButtonStyle*, ButtonSelectedStyle);
		SLATE_ATTRIBUTE(bool, bIsFocusable)
		SLATE_ATTRIBUTE(FText, Text)
		SLATE_ATTRIBUTE(EHorizontalAlignment, TextHorizontalAlignment)
		SLATE_ATTRIBUTE(EVerticalAlignment, TextVerticalAlignment)
		SLATE_ATTRIBUTE(FSlateFontInfo, Font)
		SLATE_ATTRIBUTE(FSlateColor, TextColor)
		SLATE_ATTRIBUTE(FMargin, TextMargin)
		SLATE_ATTRIBUTE(ETextJustify::Type, TextJustification)

		SLATE_ATTRIBUTE(bool, bUseIcon);
		SLATE_ATTRIBUTE(bool, bOnlyShowIconOnHoverOrSelected);
		SLATE_ATTRIBUTE(const FSlateBrush*, IconBrush);
		SLATE_ATTRIBUTE(FMargin, IconMargin);

		
		SLATE_ATTRIBUTE(bool, bUseEffectOnHover)
		SLATE_ATTRIBUTE(bool, bUseEffectOnClick)
		SLATE_ATTRIBUTE(FName, TextureParameter)
		SLATE_ATTRIBUTE(FName, ToggleParameter);
		SLATE_ATTRIBUTE(TWeakObjectPtr<UMaterialInterface>, EffectMaterial);
		SLATE_ATTRIBUTE(float, EffectDurationSeconds);

		SLATE_ARGUMENT(FName, ButtonId)


	SLATE_END_ARGS()

	/** Constructs this widget with InArgs */
	void Construct(const FArguments& InArgs);
	
	virtual bool SupportsKeyboardFocus() const override;
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& InMyGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	
	virtual void SetButtonText(const FText& NewText);
	virtual void SetButtonStyle(const FButtonStyle* NewStyle);
	virtual void SetButtonFont(const FSlateFontInfo& NewFont);
	const FName& GetButtonId() const;
	const FText& GetButtonText() const;
	void SetButtonSelectedState(const bool bSelected);
	bool IsButtonSelected() const;
	
protected:
	bool bIsFocusable;
	
private:
	TSharedPtr<STextBlock> TextBlock;
	TSharedPtr<SButton> Button;
	TSharedPtr<SImage> Icon;
	TSharedPtr<SRetainerWidget> Retainer;
	
	FName ButtonId;
	bool bOnlyShowIconOnHoverOrSelected;
	bool bIsSelected;
	bool bUseEffectOnHover;
	bool bUseEffectOnClick;
	float EffectDurationSeconds;
	FName ToggleParameter;
	
	const FButtonStyle* ButtonStyle;
	const FButtonStyle* ButtonSelectedStyle;
	
	FOnSelect SelectedStateChangedHandler;
	
	TSharedPtr<FActiveTimerHandle> EffectTimerHandle;
	
	FOnClicked OnDoubleClicked;
	
	bool StartEffect();
	void StopEffect();
	EActiveTimerReturnType EffectEnd(double InCurrentTime, float InDeltaTime);
};
