// Copyright Face Software. All Rights Reserved.


#include "UMG/Buttons/LimenButton.h"

#include "Framework/SlateDelegates.h"
#include "Kismet/GameplayStatics.h"
#include "Slate/SLimenButton.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"


ULimenButton::ULimenButton() : Super()
{
	bIsFocusable = true;
	Text = FText::FromString(TEXT("ButtonText"));
	TextColor = FColor::White;
	
	TextHorizontalAlignment = HAlign_Center;
	TextVerticalAlignment = VAlign_Center;
	
	TextJustification = ETextJustify::Center;
}

void ULimenButton::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);

	Button.Reset();
}

void ULimenButton::SetIsFocusable(const bool bInIsFocusable)
{
	bIsFocusable = bInIsFocusable;
}

void ULimenButton::SetButtonText(const FText& NewText)
{
	Text = NewText;
	if (Button.IsValid()) { Button->SetButtonText(NewText); }
}

void ULimenButton::SetButtonStyle(const FButtonStyle& NewStyle)
{
	ButtonStyle = NewStyle;
	if (Button.IsValid()) { Button->SetButtonStyle(&ButtonStyle); }
}

void ULimenButton::SetButtonNormalBrush(const FSlateBrush& NewBrush)
{
	ButtonStyle.Normal = NewBrush;
	if (Button.IsValid()) { Button->SetButtonStyle(&ButtonStyle); }
}

void ULimenButton::SetButtonFont(const FSlateFontInfo& NewFont)
{
	Font = NewFont;
	if (Button.IsValid()) { Button->SetButtonFont(Font); }
}

const FName& ULimenButton::GetButtonId() const &
{
	return Button.IsValid() ? Button->GetButtonId() : ButtonId;
}

const FText& ULimenButton::GetButtonText() const & 
{
	check(Button.IsValid())
	return Button->GetButtonText();
}

void ULimenButton::SetButtonSelectedState(const bool bSelected)
{
	if (Button.IsValid()) { Button->SetButtonSelectedState(bSelected); }
}

bool ULimenButton::IsButtonSelected() const
{
	return Button.IsValid() && Button->IsButtonSelected();
}

TSharedRef<SWidget> ULimenButton::RebuildWidget()
{
	Button = SNew(SLimenButton)
		.Visibility(EVisibility::Visible)
		.OnClicked(BIND_UOBJECT_DELEGATE(FOnClicked, OnClicked))
		.OnDoubleClicked(BIND_UOBJECT_DELEGATE(FOnClicked, OnDoubleClicked))
		.OnHovered(BIND_UOBJECT_DELEGATE(FSimpleDelegate, OnHovered))
		.OnUnhovered(BIND_UOBJECT_DELEGATE(FSimpleDelegate, OnUnhovered))
		.OnSelectedStateChange(SLimenButton::FOnSelect::CreateWeakLambda(this, [this](const bool bSelected)
		{
			if (bSelected)
			{
				OnButtonSelected.Broadcast(this);
			}
			else
			{
				OnButtonUnselected.Broadcast(this);
			}
		}))
		.ButtonStyle(&ButtonStyle)
		.ButtonSelectedStyle(&ButtonSelectedStyle)
		.bIsFocusable(bIsFocusable)
		.Text(Text)
		.TextHorizontalAlignment(TextHorizontalAlignment)
		.TextVerticalAlignment(TextVerticalAlignment)
		.Font(Font)
		.TextColor(TextColor)
		.TextMargin(TextMargin)
		.TextJustification(TextJustification)
		.bUseIcon(bUseIcon)
		.bOnlyShowIconOnHoverOrSelected(bOnlyShowIconOnHoverOrSelected)
		.IconBrush(&IconBrush)
		.IconMargin(IconMargin)
		.bUseEffectOnHover(bUseEffectOnHover)
		.bUseEffectOnClick(bUseEffectOnClick)
		.TextureParameter(TextureParameter)
		.ToggleParameter(ToggleParameter)
		.EffectMaterial(EffectMaterial)
		.EffectDurationSeconds(EffectDurationSeconds)
		.ButtonId(ButtonId);
	
	return Button.ToSharedRef();
}

FReply ULimenButton::OnClicked()
{
	OnButtonClickedEvent.Broadcast(this);
	return FReply::Handled();
}

FReply ULimenButton::OnDoubleClicked()
{
	OnButtonDoubleClickedEvent.Broadcast(this);
	return FReply::Handled();
}

void ULimenButton::OnHovered()
{
	OnButtonHoveredEvent.Broadcast(this);
}

void ULimenButton::OnUnhovered()
{	
	OnButtonUnhoveredEvent.Broadcast(this);
}
