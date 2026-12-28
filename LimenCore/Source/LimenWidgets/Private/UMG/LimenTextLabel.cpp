// Copyright FaceSoftware. All Rights Reserved.


#include "UMG/LimenTextLabel.h"

#include "Blueprint/UserWidget.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SSpacer.h"


ULimenTextLabel::ULimenTextLabel()
{
	LabelTitleTextColor = FSlateColor(FColor::White);
	LabelValueTextColor = FSlateColor(FColor::White);
}

void ULimenTextLabel::SetLabelTitle(const FText& InTitle)
{
	LabelTitle = InTitle;
	if (TitleTextBlock.IsValid())
	{
		TitleTextBlock->SetText(LabelTitle);
	}
	
	if (const TSharedPtr<SWidget> SafeWidget = GetCachedWidget())
	{
		SafeWidget->Invalidate(EInvalidateWidgetReason::Volatility);
	}
}

void ULimenTextLabel::SetLabelTitleFont(const FSlateFontInfo& InTitleFont)
{
	LabelTitleFont = InTitleFont;
	if (TitleTextBlock.IsValid())
	{
		TitleTextBlock->SetFont(LabelTitleFont);
	}
	
	if (const TSharedPtr<SWidget> SafeWidget = GetCachedWidget())
	{
		SafeWidget->Invalidate(EInvalidateWidgetReason::Volatility);
	}
}

void ULimenTextLabel::SetLabelTitlePadding(const FMargin& InPadding)
{
	LabelTitlePadding = InPadding;
	if (RootBox.IsValid())
	{
		RootBox->GetSlot(0).SetPadding(LabelTitlePadding);
	}
}

void ULimenTextLabel::SetLabelTitleTextColor(const FSlateColor& InColor)
{
	LabelTitleTextColor = InColor;
	if (TitleTextBlock.IsValid())
	{
		TitleTextBlock->SetColorAndOpacity(LabelTitleTextColor);
	}
	if (const TSharedPtr<SWidget> SafeWidget = GetCachedWidget())
	{
		SafeWidget->Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void ULimenTextLabel::SetLabelValue(const FText& InValue)
{
	LabelValue = InValue;
	if (ValueTextBlock.IsValid())
	{
		ValueTextBlock->SetText(LabelValue);
	}
	
	if (const TSharedPtr<SWidget> SafeWidget = GetCachedWidget())
	{
		SafeWidget->Invalidate(EInvalidateWidgetReason::Volatility);
	}
}

void ULimenTextLabel::SetLabelValueFont(const FSlateFontInfo& InValueFont)
{
	LabelValueFont = InValueFont;
	if (ValueTextBlock.IsValid())
	{
		ValueTextBlock->SetFont(LabelValueFont);
	}
	
	if (const TSharedPtr<SWidget> SafeWidget = GetCachedWidget())
	{
		SafeWidget->Invalidate(EInvalidateWidgetReason::Volatility);
	}
}

void ULimenTextLabel::SetLabelValuePadding(const FMargin& InPadding)
{
	LabelValuePadding = InPadding;
	if (RootBox.IsValid())
	{
		RootBox->GetSlot(1).SetPadding(LabelValuePadding);
	}
}

void ULimenTextLabel::SetLabelValueTextColor(const FSlateColor& InColor)
{
	LabelValueTextColor = InColor;
	if (ValueTextBlock.IsValid())
	{
		ValueTextBlock->SetColorAndOpacity(LabelValueTextColor);
	}
	if (const TSharedPtr<SWidget> SafeWidget = GetCachedWidget())
	{
		SafeWidget->Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void ULimenTextLabel::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	
	TitleTextBlock.Reset();
	ValueTextBlock.Reset();
	RootBox.Reset();
}

TSharedRef<SWidget> ULimenTextLabel::RebuildWidget()
{
	// return Super::RebuildWidget();
	
	TitleTextBlock = SNew(STextBlock)
		.Text(LabelTitle)
		.Font(LabelTitleFont)
		.ColorAndOpacity(LabelTitleTextColor);
	
	ValueTextBlock = SNew(STextBlock)
		.Text(LabelValue)
		.Font(LabelValueFont)
		.ColorAndOpacity(LabelValueTextColor);
	
	TSharedRef<SHorizontalBox> Root = SNew(SHorizontalBox)
		+SHorizontalBox::Slot()
		.Padding(LabelTitlePadding)
		.VAlign(LabelTitleVerticalAlignment)
		.HAlign(LabelTitleHorizontalAlignment)
		[
			TitleTextBlock.ToSharedRef()
		]
		+SHorizontalBox::Slot()
		.VAlign(LabelValueVerticalAlignment)
		.HAlign(LabelValueHorizontalAlignment)
		.Padding(LabelValuePadding)
		[
			ValueTextBlock.ToSharedRef()
		];
	
	RootBox = Root;
	return Root;
}


///
///
///


ULimenLabel::ULimenLabel()
{
}

void ULimenLabel::SetLabelTitle(const FText& InTitle)
{
	LabelTitle = InTitle;
	if (TitleTextBlock.IsValid())
	{
		TitleTextBlock->SetText(LabelTitle);
	}
}

void ULimenLabel::SetLabelTitleFont(const FSlateFontInfo& InTitleFont)
{
	LabelTitleFont = InTitleFont;
	if (TitleTextBlock.IsValid())
	{
		TitleTextBlock->SetFont(LabelTitleFont);
	}
}

void ULimenLabel::SetLabelTitlePadding(const FMargin& InPadding)
{
	LabelTitlePadding = InPadding;
	if (RootBox.IsValid())
	{
		RootBox->GetSlot(0).SetPadding(LabelTitlePadding);
	}
}

void ULimenLabel::SetLabelValue(UUserWidget* InWidget)
{
	LabelValueWidget = TStrongObjectPtr(InWidget);
	if (RootBox.IsValid())
	{
		RootBox->GetSlot(1).AttachWidget(LabelValueWidget.IsValid() ? LabelValueWidget->TakeWidget() : SNew(SSpacer));
	}
	InvalidateLayoutAndVolatility();
}

UUserWidget* ULimenLabel::GetLabelValue() const
{
	return LabelValueWidget.Get();
}

UUserWidget* ULimenLabel::GetLabelValue(TSubclassOf<UUserWidget> Class) const
{
	UUserWidget* Instance = LabelValueWidget.Get();
	return Instance && (!Class || Instance->IsA(Class)) ? Instance : nullptr;
}

void ULimenLabel::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	TitleTextBlock.Reset();
	RootBox.Reset();
}

TSharedRef<SWidget> ULimenLabel::RebuildWidget()
{
	// return Super::RebuildWidget();

	// The designer preview follows the class picker; at runtime an assigned instance is kept
	if (IsDesignTime() && LabelValueWidget.IsValid() && LabelValueWidget->GetClass() != LabelValue.Get())
	{
		LabelValueWidget.Reset();
	}
	
	if (LabelValue && !LabelValueWidget.IsValid())
	{
		auto* ValueWidget = UUserWidget::CreateWidgetInstance(*this, LabelValue, NAME_None);
		LabelValueWidget = TStrongObjectPtr(ValueWidget);
	}
	
	TitleTextBlock = SNew(STextBlock)
		.Text(LabelTitle)
		.Font(LabelTitleFont);
	
	TSharedRef<SHorizontalBox> Root = SNew(SHorizontalBox)
		+SHorizontalBox::Slot()
		.Padding(LabelTitlePadding)
		.VAlign(LabelTitleVerticalAlignment)
		.HAlign(LabelTitleHorizontalAlignment)
		[
			TitleTextBlock.ToSharedRef()
		]
		+SHorizontalBox::Slot()
		.Padding(LabelValuePadding)
		.VAlign(LabelValueVerticalAlignment)
		.HAlign(LabelValueHorizontalAlignment)
		[
			LabelValueWidget.IsValid() ? LabelValueWidget->TakeWidget() : SNew(SSpacer)
		];
	
	RootBox = Root;
	return Root;
}
