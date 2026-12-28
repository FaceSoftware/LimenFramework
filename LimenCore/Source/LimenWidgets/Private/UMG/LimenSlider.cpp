// Copyright © 2024 FaceSoftware. All rights reserved.


#include "UMG/LimenSlider.h"

#include "TimerManager.h"
#include "Engine/World.h"


ULimenSlider::ULimenSlider() : Super(),
                               bClampValueToDecimals(true),
                               bCanReceiveFocus(false), SliderInputMethod(ELimenSliderInputMethod::MousePosition), InitialSliderValue(0.f), DecimalDigits(1),
                               SliderMinValue(0), SliderMaxValue(1),
                               bUserCanEditValue(false),
                               SliderKeyInputTimerExponent(1.f), StartingKeyInputInterval(1.f),
                               MinKeyInputInterval(.2f),
                               SliderOrientation(ELimenSliderOrientation::Horizontal),
                               bSmoothInterpSliderToValue(false),
                               InterpSpeed(1.f),
                               SliderPadding(FMargin(4.f)),
                               SliderDisplayMethod(ELimenSliderDisplay::Value),
                               DisplayBoxWidth(100.f),
                               DisplayHorizontalAlignment(HAlign_Center),
							   DisplayVerticalAlignment(VAlign_Center),
							   TextColor(FColor::White),
							   InvalidTextColor(FColor::Yellow),
							   NumberTextJustification(ETextJustify::Type::Center)
{
	InitialSliderValue = SliderMinValue;
	
	SliderBrush.DrawAs = ESlateBrushDrawType::Type::Image;
	SliderBrush.Margin = FMargin();
	SliderBrush.Tiling = ESlateBrushTileType::Type::NoTile;
	SliderBrush.ImageType = ESlateBrushImageType::Type::NoImage;
	SliderBrush.ImageSize = FVector2D(0.f);
	SliderBrush.TintColor = FLinearColor::White;
	
	BackgroundBrush.DrawAs = ESlateBrushDrawType::Type::Image;
	BackgroundBrush.Margin = FMargin();
	BackgroundBrush.Tiling = ESlateBrushTileType::Type::NoTile;
	BackgroundBrush.ImageType = ESlateBrushImageType::Type::NoImage;
	BackgroundBrush.ImageSize = FVector2D(0.f);
	BackgroundBrush.TintColor = FLinearColor::Transparent;
	
	SliderBackgroundBrush.DrawAs = ESlateBrushDrawType::Type::Image;
	SliderBackgroundBrush.Margin = FMargin();
	SliderBackgroundBrush.Tiling = ESlateBrushTileType::Type::NoTile;
	SliderBackgroundBrush.ImageType = ESlateBrushImageType::Type::NoImage;
	SliderBackgroundBrush.ImageSize = FVector2D(0.f);
	SliderBackgroundBrush.TintColor = FLinearColor::Transparent;
	
	SliderBackgroundHoveredBrush.DrawAs = ESlateBrushDrawType::Type::Image;
	SliderBackgroundHoveredBrush.Margin = FMargin();
	SliderBackgroundHoveredBrush.Tiling = ESlateBrushTileType::Type::NoTile;
	SliderBackgroundHoveredBrush.ImageType = ESlateBrushImageType::Type::NoImage;
	SliderBackgroundHoveredBrush.ImageSize = FVector2D(0.f);
	SliderBackgroundHoveredBrush.TintColor = FLinearColor(1.f, 1.f, 1.f, .1f);
	
	SliderBackgroundPressedBrush.DrawAs = ESlateBrushDrawType::Type::Image;
	SliderBackgroundPressedBrush.Margin = FMargin();
	SliderBackgroundPressedBrush.Tiling = ESlateBrushTileType::Type::NoTile;
	SliderBackgroundPressedBrush.ImageType = ESlateBrushImageType::Type::NoImage;
	SliderBackgroundPressedBrush.ImageSize = FVector2D(0.f);
	SliderBackgroundPressedBrush.TintColor = FLinearColor(1.f, 1.f, 1.f, .2f);
	
	BorderBrush.DrawAs = ESlateBrushDrawType::Type::Border;
	BorderBrush.Margin = FMargin(1.f);
	BorderBrush.Tiling = ESlateBrushTileType::Type::NoTile;
	BorderBrush.ImageType = ESlateBrushImageType::Type::FullColor;
	BorderBrush.ImageSize = FVector2D(0.f);
	BorderBrush.TintColor = FLinearColor::White;
}

void ULimenSlider::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);

	Slider.Reset();
}

float ULimenSlider::GetValue() const
{
	if (Slider.IsValid())
	{
		return Slider->GetValue();
	}
	
	checkNoEntry()
	return NAN;
}

void ULimenSlider::SetValue(const float NewValue)
{
	if (Slider.IsValid())
	{
		Slider->SetValue(NewValue);
	}
	else
	{
		InitialSliderValue = NewValue;
	}
}

void ULimenSlider::SetValueRange(const FFloatRange& NewRange)
{
	if (NewRange.HasLowerBound() && NewRange.HasUpperBound())
	{
		SliderMaxValue = NewRange.GetUpperBoundValue();
		SliderMinValue = NewRange.GetLowerBoundValue();
		
		if (Slider.IsValid()) { Slider->SetValueRange(NewRange); }
	}
}

void ULimenSlider::SetDecimalDigitsCount(const int32 NewDecimalDigits)
{
	DecimalDigits = NewDecimalDigits;
	if (Slider.IsValid())
	{
		Slider->SetDecimalDigitsCount(DecimalDigits);
	}
}

int32 ULimenSlider::GetDecimalDigitsCount() const
{
	return DecimalDigits;
}

void ULimenSlider::SetBlinkState(const bool bNewState)
{
	if (!Slider.IsValid()) { return; }
	Slider->SetBlinkState(bNewState);
}

void ULimenSlider::SetBlinkColor(const FSlateColor InColor)
{
	BlinkColor = InColor;
	if (Slider.IsValid())
	{
		Slider->SetBlinkColor(InColor);
	}
}

bool ULimenSlider::IsBlinking() const
{
	return Slider.IsValid() ? Slider->IsBlinking() : false;
}

void ULimenSlider::SetUserCanEditValue(const bool bCanEdit)
{
	if (bUserCanEditValue == bCanEdit) { return; }
	
	bUserCanEditValue = bCanEdit;
	if (Slider.IsValid())
	{
		Slider->SetUserCanEditValue(bUserCanEditValue);
	}
}

bool ULimenSlider::UserCanEditValue() const
{
	return Slider.IsValid() ? Slider->UserCanEditValue() : bUserCanEditValue;
}

float ULimenSlider::GetStepSize() const
{
	if (Slider.IsValid())
	{
		return Slider->GetStepSize();
	}
	
	checkNoEntry()
	return NAN;
}

void ULimenSlider::SetSmoothInterpSliderToValue(bool bValue)
{
	bSmoothInterpSliderToValue = bValue;
	if (Slider)
	{
		Slider->SetSmoothInterpSliderToValue(bSmoothInterpSliderToValue);
	}
}

bool ULimenSlider::SmoothInterpSliderToValue() const
{
	return bSmoothInterpSliderToValue;
}

TSharedRef<SWidget> ULimenSlider::RebuildWidget()
{
	// return Super::RebuildWidget();

	const SLimenSlider::ELimenSliderInputMethod RawInputMethod = static_cast<SLimenSlider::ELimenSliderInputMethod>(SliderInputMethod);
	const SLimenSlider::ELimenSliderDisplay RawSliderDisplayMethod = static_cast<SLimenSlider::ELimenSliderDisplay>(SliderDisplayMethod);
	const TArray<SLimenSlider::FValueColor> RawValueColors = FValueColor::ConvertArrayToRaw(ValueColors);
	const SLimenSlider::EOrientation RawSliderOrientation = static_cast<SLimenSlider::EOrientation>(SliderOrientation);
	
	Slider = SNew(SLimenSlider)
		.OnNewValueSet(BIND_UOBJECT_DELEGATE(SLimenSlider::FNewValueSet, NewValueSet))
		.OnBlinkStateChanged(BIND_UOBJECT_DELEGATE(SLimenSlider::FBlinkEvent, BlinkStateChanged))
		.bCanReceiveFocus(bCanReceiveFocus)
		.SliderOrientation(RawSliderOrientation)
		.bInvertFillDirection(bInvertFillDirection)
		.bSmoothInterpSliderToValue(bSmoothInterpSliderToValue)
		.InterpSpeed(InterpSpeed)
		.SliderInputMethod(RawInputMethod)
		.InitialSliderValue(InitialSliderValue)
		.DecimalDigits(DecimalDigits)
		.SliderMinValue(SliderMinValue)
		.SliderMaxValue(SliderMaxValue)
		.BackgroundBrush(&BackgroundBrush)
		.SliderBackgroundBrush(&SliderBackgroundBrush)
		.SliderBackgroundHoveredBrush(&SliderBackgroundHoveredBrush)
		.SliderBackgroundPressedBrush(&SliderBackgroundPressedBrush)
		.BorderBrush(&BorderBrush)
		.BorderPadding(BorderPadding)
		.SliderBrush(&SliderBrush)
		.SliderPadding(SliderPadding)
		.BlinkColor(BlinkColor)
		.BlinkSpeed(BlinkSpeed)
		.SliderDisplayMethod(RawSliderDisplayMethod)
		.ValueColors(RawValueColors)
		.DisplayBoxWidth(DisplayBoxWidth)
		.bUserCanEditValue(bUserCanEditValue)
		.DisplayHorizontalAlignment(DisplayHorizontalAlignment)
		.DisplayVerticalAlignment(DisplayVerticalAlignment)
		.CustomImageBrush(&CustomImageBrush)
		.TextColor(TextColor)
		.InvalidTextColor(InvalidTextColor)
		.NumberTextFont(NumberTextFont)
		.NumberTextJustification(NumberTextJustification)
		.NumberTextMargin(NumberTextMargin)
		.SliderKeyInputTimerExponent(SliderKeyInputTimerExponent)
		.StartingKeyInputInterval(StartingKeyInputInterval)
		.MinKeyInputInterval(MinKeyInputInterval)
		.bClampValueToDecimals(SliderDisplayMethod == ELimenSliderDisplay::Value ? bClampValueToDecimals : false);
	
	return Slider.ToSharedRef();
}

void ULimenSlider::NewValueSet(const float Value, const SLimenSlider::ELimenSliderInput Input)
{
	OnNewValueSet.Broadcast(static_cast<ELimenSliderInput>(Input), Value);
}

void ULimenSlider::BlinkStateChanged(const bool bIsBlinking)
{
	OnBlink.Broadcast(bIsBlinking);
}
