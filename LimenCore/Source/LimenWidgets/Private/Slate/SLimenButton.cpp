// Copyright FaceSoftware. All rights reserved.


#include "Slate/SLimenButton.h"

#include "SlateOptMacros.h"
#include "Components/HorizontalBox.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Runtime/SlateCore/Private/Application/ActiveTimerHandle.h"
#include "Slate/SRetainerWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"

BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION

SLimenButton::SLimenButton() : bIsFocusable(false), bOnlyShowIconOnHoverOrSelected(false), bIsSelected(false),
                               bUseEffectOnHover(false),
                               bUseEffectOnClick(false),
                               EffectDurationSeconds(0),
                               ButtonStyle(nullptr),
                               ButtonSelectedStyle(nullptr)
{
}

void SLimenButton::Construct(const FArguments& InArgs)
{
	bCanSupportFocus = bIsFocusable = InArgs._bIsFocusable.Get();
	ButtonId = InArgs._ButtonId;
	bOnlyShowIconOnHoverOrSelected = InArgs._bOnlyShowIconOnHoverOrSelected.Get();
	SelectedStateChangedHandler = InArgs._OnSelectedStateChange;
	ButtonStyle = InArgs._ButtonStyle.Get();
	ButtonSelectedStyle = InArgs._ButtonSelectedStyle.Get();
	bUseEffectOnHover = InArgs._bUseEffectOnHover.Get();
	bUseEffectOnClick = InArgs._bUseEffectOnClick.Get();
	EffectDurationSeconds = InArgs._EffectDurationSeconds.Get();
	ToggleParameter = InArgs._ToggleParameter.Get();
	OnDoubleClicked = InArgs._OnDoubleClicked;
	
	
	TSharedRef HorizontalBox = SNew(SHorizontalBox);
	
	TextBlock = SNew(STextBlock)
		.Visibility(EVisibility::HitTestInvisible)
		.Text(InArgs._Text)
		.ColorAndOpacity(InArgs._TextColor)
		.Font(InArgs._Font)
		.Justification(InArgs._TextJustification)
		.Visibility(EVisibility::HitTestInvisible);
	
	TSharedPtr<SWidget> TextBlockRoot = HorizontalBox;
	if (InArgs._bUseIcon.Get())
	{
		Icon = SNew(SImage)
			.Visibility(EVisibility::HitTestInvisible)
			.Image(InArgs._IconBrush)
			.Visibility(bOnlyShowIconOnHoverOrSelected ? EVisibility::Hidden : EVisibility::HitTestInvisible);
		
		HorizontalBox->AddSlot()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Center)
			.SizeParam(FAuto())
			.Padding(InArgs._IconMargin)
			[
				Icon.ToSharedRef()
			];
		
		HorizontalBox->AddSlot()
			.HAlign(InArgs._TextHorizontalAlignment.Get())
			.VAlign(InArgs._TextVerticalAlignment.Get())
			.SizeParam(FStretch())
			.Padding(InArgs._TextMargin)
			[
				TextBlock.ToSharedRef()
			];
	}
	else
	{
		HorizontalBox->AddSlot()
		.HAlign(InArgs._TextHorizontalAlignment.Get())
		.VAlign(InArgs._TextVerticalAlignment.Get())
		.SizeParam(FStretch())
		.Padding(InArgs._TextMargin)
		[
			TextBlock.ToSharedRef()
		];
		
		TextBlockRoot = HorizontalBox;
	}
	
	if (bUseEffectOnHover || bUseEffectOnClick)
	{
		Retainer = SNew(SRetainerWidget).Visibility(EVisibility::HitTestInvisible) 
			[
				TextBlockRoot.ToSharedRef()
			];
		Retainer->SetTextureParameter(InArgs._TextureParameter.Get());
		Retainer->SetEffectMaterial(InArgs._EffectMaterial.Get().Get());
			
		TextBlockRoot = Retainer;
	}
	
	Button = SNew(SButton)
		.Visibility(EVisibility::Visible)
		.ButtonStyle(InArgs._ButtonStyle.Get())
		.IsFocusable(bIsFocusable)
		.OnClicked(InArgs._OnClicked)
		.OnPressed(InArgs._OnPressed)
		.OnReleased(InArgs._OnReleased)
		.OnHovered(InArgs._OnHovered)
		.OnUnhovered(InArgs._OnUnhovered)
		.OnReceivedFocus(InArgs._OnReceivedFocus)
		.OnLostFocus(InArgs._OnLostFocus)
		.OnSlateButtonDragDetected(InArgs._OnSlateButtonDragDetected)
		.OnSlateButtonDragEnter(InArgs._OnSlateButtonDragEnter)
		.OnSlateButtonDragLeave(InArgs._OnSlateButtonDragLeave)
		.OnSlateButtonDragOver(InArgs._OnSlateButtonDragOver)
		.OnSlateButtonDrop(InArgs._OnSlateButtonDrop);

	const TSharedRef<SOverlay> Root = SNew(SOverlay)
		.Visibility(EVisibility::SelfHitTestInvisible)
		+SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			Button.ToSharedRef()
		]
		+SOverlay::Slot()
		.HAlign(InArgs._TextHorizontalAlignment.Get())
		.VAlign(InArgs._TextVerticalAlignment.Get())
		[
			TextBlockRoot.ToSharedRef()
		];
	
	ChildSlot
	[
		Root
	];
	
}

bool SLimenButton::SupportsKeyboardFocus() const
{
	return bIsFocusable;
}

FReply SLimenButton::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	if (Button.IsValid())
	{
		return FReply::Handled().SetUserFocus(Button.ToSharedRef(), InFocusEvent.GetCause());
	}
	
	return SCompoundWidget::OnFocusReceived(MyGeometry, InFocusEvent);
}

FReply SLimenButton::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (bUseEffectOnClick && StartEffect())
	{
		return FReply::Handled();
	}
	
	return SCompoundWidget::OnMouseButtonDown(MyGeometry, MouseEvent);
}

FReply SLimenButton::OnMouseButtonDoubleClick(const FGeometry& InMyGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
	{
		if (OnDoubleClicked.IsBound())
		{
			if (FReply Reply = OnDoubleClicked.Execute(); Reply.IsEventHandled()) { return Reply; }
		}
	}
	return SCompoundWidget::OnMouseButtonDoubleClick(InMyGeometry, InMouseEvent);
}

void SLimenButton::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{	
	if (Icon.IsValid() && bOnlyShowIconOnHoverOrSelected)
	{
		Icon->SetVisibility(EVisibility::HitTestInvisible);
	}
	
	if (bUseEffectOnHover) { StartEffect(); }
	
	SCompoundWidget::OnMouseEnter(MyGeometry, MouseEvent);
}

void SLimenButton::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseLeave(MouseEvent);
	
	if (Icon.IsValid() && bOnlyShowIconOnHoverOrSelected && !bIsSelected)
	{
		Icon->SetVisibility(EVisibility::Hidden);
	}
}

void SLimenButton::SetButtonText(const FText& NewText)
{
	if (TextBlock.IsValid())
	{
		TextBlock->SetText(NewText);
	}
}

void SLimenButton::SetButtonStyle(const FButtonStyle* NewStyle)
{
	if (Button.IsValid())
	{
		Button->SetButtonStyle(NewStyle);
	}
}

void SLimenButton::SetButtonFont(const FSlateFontInfo& NewFont)
{
	if (TextBlock.IsValid())
	{
		TextBlock->SetFont(NewFont);
	}
}

const FName& SLimenButton::GetButtonId() const
{
	return ButtonId;
}

const FText& SLimenButton::GetButtonText() const
{
	if (TextBlock.IsValid())
	{
		return TextBlock->GetText();
	}
	
	static const FText NoText = FText();
	return NoText;
}

void SLimenButton::SetButtonSelectedState(const bool bSelected)
{
	if (bIsSelected == bSelected) { return; }
	bIsSelected = bSelected;
	
	if (Icon.IsValid() && bOnlyShowIconOnHoverOrSelected)
	{
		Icon->SetVisibility(bIsSelected ? EVisibility::HitTestInvisible : EVisibility::Hidden);
	}
	if (Button.IsValid())
	{
		Button->SetButtonStyle(bIsSelected ? ButtonSelectedStyle : ButtonStyle);
	}
	
	SelectedStateChangedHandler.ExecuteIfBound(bIsSelected);
}

bool SLimenButton::IsButtonSelected() const
{
	return bIsSelected;
}

bool SLimenButton::StartEffect()
{
	if (!Retainer.IsValid() || !Retainer->GetEffectMaterial()) { return false; }
	
	StopEffect();
	
	Retainer->GetEffectMaterial()->SetScalarParameterValue(ToggleParameter, 1.f);
		
	EffectTimerHandle = RegisterActiveTimer(EffectDurationSeconds, FWidgetActiveTimerDelegate::CreateSP(this, &SLimenButton::EffectEnd));
	return true;
}

void SLimenButton::StopEffect()
{
	if (EffectTimerHandle.IsValid())
	{
		UnRegisterActiveTimer(EffectTimerHandle.ToSharedRef());
		EffectTimerHandle.Reset();
	}
}

EActiveTimerReturnType SLimenButton::EffectEnd(double InCurrentTime, float InDeltaTime)
{
	if (LIKELY(Retainer.IsValid() && Retainer->GetEffectMaterial()))
	{
		Retainer->GetEffectMaterial()->SetScalarParameterValue(ToggleParameter, 0.f);
	}
	
	return EActiveTimerReturnType::Stop;
}

END_SLATE_FUNCTION_BUILD_OPTIMIZATION
