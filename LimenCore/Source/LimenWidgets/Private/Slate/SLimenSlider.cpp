// Copyright FaceSoftware. All rights reserved.


#include "Slate/SLimenSlider.h"

#include "SlateOptMacros.h"
#include "BlueprintLibraries/LimenCoreStatics.h"
#include "BlueprintLibraries/LimenMath.h"
#include "Components/HorizontalBox.h"
#include "Framework/Application/SlateApplication.h"
#include "Slate/SMouseDetector.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"


BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION

SLimenSlider::SLimenSlider() : bIsFocusable(false), CurrentSliderValue(0), bIsDragging(false), bIsHovering(false),
                               PreviousMouseCursor(),
                               bShouldRevertCursorIcon(false),
                               LastInputType(),
                               bIsBlinking(false),
                               bIsBlinkColorActive(false), SliderDisplayMethod(), InputTimerTickCount(0),
                               ValueChangeMultiplier(0)
{
}

void SLimenSlider::Construct(const FArguments& InArgs)
{
	bCanSupportFocus = bIsFocusable = InArgs._bCanReceiveFocus;
	
	OnNewValueSet = InArgs._OnNewValueSet;
	OnBlinkStateChanged = InArgs._OnBlinkStateChanged;
	SliderMinValue = InArgs._SliderMinValue;
	SliderMaxValue = InArgs._SliderMaxValue;
	DecimalDigits = InArgs._DecimalDigits;
	BlinkSpeed = InArgs._BlinkSpeed;
	BlinkColor = InArgs._BlinkColor;
	bUserCanEditValue = InArgs._bUserCanEditValue;
	BackgroundBrush = InArgs._BackgroundBrush;
	SliderBackgroundBrush = InArgs._SliderBackgroundBrush;
	SliderBackgroundHoveredBrush = InArgs._SliderBackgroundHoveredBrush;
	SliderBackgroundPressedBrush = InArgs._SliderBackgroundPressedBrush;
	ValueColors = InArgs._ValueColors;
	TextColor = InArgs._TextColor;
	InvalidTextColor = InArgs._InvalidTextColor;
	SliderInputMethod = InArgs._SliderInputMethod;
	SliderKeyInputTimerExponent = InArgs._SliderKeyInputTimerExponent;
	StartingKeyInputInterval = InArgs._StartingKeyInputInterval;
	MinKeyInputInterval = InArgs._MinKeyInputInterval;
	SliderDisplayMethod = InArgs._SliderDisplayMethod;
	
	TSharedRef<SWidget> EditorOrSpacer = SNew(SSpacer);
	if (InArgs._bUserCanEditValue.Get())
	{
		InputDetector = SNew(SMouseDetector)
			.OnMouseButtonDown(this, &SLimenSlider::OnPressed)
			.OnMouseButtonUp(this, &SLimenSlider::OnReleased)
			.OnMouseMove(this, &SLimenSlider::OnMoved)
			.OnMouseHover(this, &SLimenSlider::OnHover)
			.OnMouseUnHover(this, &SLimenSlider::OnUnHover)
			.OnKeyDown(this, &SLimenSlider::OnKeyDown)
			.bIsFocusable(false);
		
		EditorOrSpacer = InputDetector.ToSharedRef();
	}
	
	SliderImage = SNew(SImage)
		.Image(InArgs._SliderBrush);

	SliderBackground = SNew(SImage)
		.Image(InArgs._SliderBackgroundBrush)
		.ColorAndOpacity(FSlateColor(FColor::White));

	const TSharedRef<SHorizontalBox> HorizontalBox = SNew(SHorizontalBox).Clipping(EWidgetClipping::ClipToBounds)
	+SHorizontalBox::Slot()
	.SizeParam(FStretch())
	.HAlign(HAlign_Fill)
	.VAlign(VAlign_Fill)
	[
		SNew(SOverlay).Clipping(EWidgetClipping::ClipToBounds)
		+SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		.Padding(0.f)
		[
			SliderBackground.ToSharedRef()
		]
		+SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		.Padding(InArgs._BorderPadding)
		[
			SNew(SBorder)
			.BorderImage(InArgs._BorderBrush.Get())
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			.PixelSnappingMethod(EWidgetPixelSnapping::Disabled)
			.Clipping(EWidgetClipping::ClipToBounds)
		]
		+SOverlay::Slot()
		.Padding(InArgs._SliderPadding)
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[					
			SliderImage.ToSharedRef()
		]
		+SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		.Padding(0.f)
		[
			EditorOrSpacer
		]
	];

	switch (InArgs._SliderDisplayMethod)
	{
	case ELimenSliderDisplay::Value:
		{
			SliderTextDisplay = SNew(SEditableText)
				.Font(InArgs._NumberTextFont)
				.Justification(InArgs._NumberTextJustification.Get())
				.Text(GetValueAsText())
				.ColorAndOpacity(FSlateColor(FColor::White))
				.OnTextChanged(this, &SLimenSlider::TextValueChanged)
				.OnTextCommitted(this, &SLimenSlider::TextValueCommited);
			
			SliderDisplay = SliderTextDisplay;
		}
		break;

	case ELimenSliderDisplay::CustomImage:
		{
			SliderImageDisplay = SNew(SImage)
				.ColorAndOpacity(FSlateColor(FColor::White))
				.Image(InArgs._CustomImageBrush.Get());

			SliderDisplay = SliderImageDisplay;
		}
		break;

	case ELimenSliderDisplay::None:
	default:
		{
			SliderDisplay = SNew(SSpacer);
		}
		break;
	}

	HorizontalBox->AddSlot()
		.Padding(InArgs._NumberTextMargin)
		.SizeParam(FAuto())
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(InArgs._DisplayBoxWidth.Get())
			.HAlign(InArgs._DisplayHorizontalAlignment.Get())
			.VAlign(InArgs._DisplayVerticalAlignment.Get())
			[
				SliderDisplay.ToSharedRef()
			]
		];

	Root = SNew(SOverlay)
		+SOverlay::Slot() // Background
		[
			SNew(SImage).Image(InArgs._BackgroundBrush.Get())
		]
		+SOverlay::Slot() // Slider
		[
			HorizontalBox
		];
	
	ChildSlot
	[
		Root.ToSharedRef()
	];
}

FReply SLimenSlider::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (!InKeyEvent.IsRepeat())
	{
		const FKey NewKey = InKeyEvent.GetKey();
	
		const bool bIsLeft = NewKey == EKeys::Left || NewKey == EKeys::Gamepad_DPad_Left;
		const bool bIsRight = NewKey == EKeys::Right || NewKey == EKeys::Gamepad_DPad_Right;

		if (const bool bIsValidInput = bIsLeft || bIsRight; bIsValidInput)
		{
			LastValidKeyInput = NewKey;
		
			if (bIsLeft)
			{
				ValueChangeMultiplier = -1;
			}
			else if (bIsRight)
			{
				ValueChangeMultiplier = 1;
			}
	
			if (ValueChangeMultiplier != 0)
			{		
				if (InputTimerHandle.IsValid())
				{
					UnRegisterActiveTimer(InputTimerHandle.ToSharedRef());
				}
				
				// Trigger value change
				InputTimerTickCount = 0;
				TickChangeSliderValue(0.f, 0.f);
				return FReply::Handled();
			}
		}
		
		if (SliderTextDisplay.IsValid() && (NewKey == EKeys::Enter || NewKey == EKeys::Gamepad_FaceButton_Bottom))
		{
			return FReply::Handled().SetUserFocus(SliderTextDisplay.ToSharedRef(), EFocusCause::SetDirectly);
		}
	}
	
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

FReply SLimenSlider::OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey NewKey = InKeyEvent.GetKey();
	const bool bIsLeft = NewKey == EKeys::Left || NewKey == EKeys::Gamepad_DPad_Left;
	const bool bIsRight = NewKey == EKeys::Right || NewKey == EKeys::Gamepad_DPad_Right;

	if (const bool bIsValidInput = bIsLeft || bIsRight; bIsValidInput)
	{
		ValueChangeMultiplier = 0;
		return FReply::Handled();
	}
	
	return SCompoundWidget::OnKeyUp(MyGeometry, InKeyEvent);
}

bool SLimenSlider::SupportsKeyboardFocus() const
{
	// return SCompoundWidget::SupportsKeyboardFocus();
	return bIsFocusable;
}

float SLimenSlider::GetValue() const
{
	return CurrentSliderValue;
}

void SLimenSlider::SetValue(const float NewValue)
{
	SetValueInternal(ELimenSliderInput::Code, NewValue, false);
}

void SLimenSlider::SetValueRange(const FFloatRange& NewRange)
{
	if (NewRange.HasLowerBound() && NewRange.HasUpperBound())
	{
		SliderMaxValue = NewRange.GetUpperBoundValue();
		SliderMinValue = NewRange.GetLowerBoundValue();
		SetValueInternal(ELimenSliderInput::Code, CurrentSliderValue, false);
	}
}

void SLimenSlider::SetDecimalDigitsCount(const int32 NewDecimalDigits)
{
	DecimalDigits = NewDecimalDigits;
	SetValueInternal(ELimenSliderInput::Code, CurrentSliderValue, false);
}

int32 SLimenSlider::GetDecimalDigitsCount() const
{
	return DecimalDigits.Get();
}

void SLimenSlider::SetBlinkState(const bool bNewState)
{
	if (bIsBlinking == bNewState) return;
	
	bIsBlinking = bNewState;
	bIsBlinkColorActive = false;

	if (bIsBlinking)
	{
		BlinkTimerHandle = RegisterActiveTimer(BlinkSpeed.Get(), FWidgetActiveTimerDelegate::CreateSP(this, &SLimenSlider::SetBlink));
	}
	else
	{
		UnRegisterActiveTimer(BlinkTimerHandle.ToSharedRef());
		BlinkTimerHandle.Reset();

		SetColorBasedOnValue(GetValue());
	}
}

void SLimenSlider::SetBlinkColor(const FSlateColor& InColor)
{
	BlinkColor = InColor;
	if (bIsBlinkColorActive)
	{
		SetBlink(0.f, 0.f);
		bIsBlinkColorActive = true;
	}
}

bool SLimenSlider::IsBlinking() const
{
	return bIsBlinking;
}

void SLimenSlider::SetUserCanEditValue(bool bCanEdit)
{
	if (bUserCanEditValue.Get() == bCanEdit) { return; }
	
	bUserCanEditValue = bCanEdit;
	Invalidate(EInvalidateWidgetReason::ChildOrder);
}

bool SLimenSlider::UserCanEditValue() const
{
	return bUserCanEditValue.Get();
}

float SLimenSlider::GetStepSize() const
{
	return FMath::Pow(10.0f, -static_cast<float>(DecimalDigits.Get()));
}

void SLimenSlider::OnHover(const FGeometry& InGeometry, const FPointerEvent& Event)
{
	bIsHovering = true;
	PreviousMouseCursor = GetCursor().Get(EMouseCursor::Default);
	bShouldRevertCursorIcon = false;
	SetCursor(EMouseCursor::ResizeLeftRight);
	
	if (!bIsDragging) { SliderBackground->SetImage(SliderBackgroundHoveredBrush); }
}

void SLimenSlider::OnUnHover(const FPointerEvent& Event)
{
	bIsHovering = false;
	bShouldRevertCursorIcon = true;
	if (!bIsDragging)
	{
		SliderBackground->SetImage(SliderBackgroundBrush);
	}
}

FReply SLimenSlider::OnPressed(const FGeometry& InGeometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bIsDragging = true;

		switch (SliderInputMethod.Get())
		{
		case ELimenSliderInputMethod::MousePosition:
			{
				const FVector2D& MouseScreenPosition = Event.GetScreenSpacePosition();
				const float LocalMouseX = InGeometry.AbsoluteToLocal(MouseScreenPosition).X;
				UpdateSliderPositionWithCursorPosition(InGeometry, LocalMouseX);
			}
			break;

		default:
			break;
		}
		
		SliderBackground->SetImage(SliderBackgroundPressedBrush);
		
		return FReply::Handled().CaptureMouse(InputDetector.ToSharedRef());
	}

	return FReply::Unhandled();
}

FReply SLimenSlider::OnReleased(const FGeometry& InGeometry, const FPointerEvent& Event)
{
	if (bIsDragging && Event.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bIsDragging = false;
		
		SliderBackground->SetImage(bIsHovering ? SliderBackgroundHoveredBrush : SliderBackgroundBrush);
		
		if (bShouldRevertCursorIcon) { SetCursor(PreviousMouseCursor); }

		return FReply::Handled().ReleaseMouseCapture();
	}

	return FReply::Unhandled();
}

FReply SLimenSlider::OnMoved(const FGeometry& InGeometry, const FPointerEvent& Event)
{
	if (bIsDragging)
	{
		switch (SliderInputMethod.Get())
		{
		case ELimenSliderInputMethod::Drag:
			{
				LastMousePosition = Event.GetScreenSpacePosition();
				UpdateSliderPositionWithDelta(InGeometry, (Event.GetScreenSpacePosition() - LastMousePosition).X);
			}
			break;

		case ELimenSliderInputMethod::MousePosition:
			{
				const FVector2D& MouseScreenPosition = Event.GetScreenSpacePosition();
				const float LocalMouseX = InGeometry.AbsoluteToLocal(MouseScreenPosition).X;
				UpdateSliderPositionWithCursorPosition(InGeometry, LocalMouseX);
			}
			break;
		}

		return FReply::Handled();
	}

	return FReply::Unhandled();
}

void SLimenSlider::TextValueChanged(const FText& InText)
{
	FString InputString = InText.ToString();
	if (InputString.IsEmpty())
	{
		SliderTextDisplay->SetColorAndOpacity(TextColor);
		return;
	}
	
	if (InputString.IsNumeric())
	{
		SliderTextDisplay->SetColorAndOpacity(ValidateTextInput(InputString) ? TextColor : InvalidTextColor);
	}
	else
	{
		InputString.RemoveAt(InputString.Len() - 1);
		SliderTextDisplay->SetText(FText::FromString(InputString));
	}
}

void SLimenSlider::TextValueCommited(const FText& InText, const ETextCommit::Type CommitType)
{
	if (!InText.IsNumeric())
	{
		SetValueInternal(ELimenSliderInput::Typed, CurrentSliderValue, false);
		return;
	}

	const FString NewValueString = InText.ToString();
	if (!ValidateTextInput(NewValueString))
	{
		SetValueInternal(ELimenSliderInput::Typed, CurrentSliderValue, false);
		return;
	}
	
	const float NewValue = FCString::Atof(*NewValueString);
	SetValueInternal(ELimenSliderInput::Typed, FMath::Clamp(NewValue, SliderMinValue.Get(), SliderMaxValue.Get()), true);
}

void SLimenSlider::ValueChanged(ELimenSliderInput InputType, float NewValue)
{
	if (!bIsBlinking && !bIsBlinkColorActive)
	{
		SetColorBasedOnValue(NewValue);
	}
}

bool SLimenSlider::ValidateTextInput(const FString& InputText) const
{
	if (InputText.IsEmpty() || !InputText.IsNumeric())
	{
		return false;
	}

	if (const float Value = FCString::Atof(*InputText);
		FMath::IsNaN(Value) || !FMath::IsFinite(Value) || Value > SliderMaxValue.Get() || Value < SliderMinValue.Get())
	{
		return false;
	}

	return true;
}

FText SLimenSlider::GetValueAsText() const
{
	FNumberFormattingOptions Options;
	Options.AlwaysSign = false;
	Options.UseGrouping = false;
	Options.IndicateNearlyInteger = false;
	Options.RoundingMode = ERoundingMode::HalfFromZero;
	Options.MinimumIntegralDigits = 1;
	// Options.MaximumIntegralDigits = default;
	Options.MinimumFractionalDigits = DecimalDigits.Get();
	Options.MaximumFractionalDigits = DecimalDigits.Get();

	return FText::AsNumber(CurrentSliderValue, &Options);
}

void SLimenSlider::UpdateSliderPositionWithDelta(const FGeometry& MyGeometry, const float DeltaX)
{
	const float SliderWidth = MyGeometry.GetLocalSize().X;
	if (FMath::IsNearlyZero(SliderWidth)) return; // Prevent division by zero

	const float SliderDelta = DeltaX / SliderWidth;

	const float Min = SliderMinValue.Get();
	const float Max = SliderMaxValue.Get();
	const float NewValue = FMath::Clamp(CurrentSliderValue + SliderDelta * (Max - Min),
										Min,
										Max);

	SetValueInternal(ELimenSliderInput::MouseDrag, NewValue, true);
}

void SLimenSlider::UpdateSliderPositionWithCursorPosition(const FGeometry& MyGeometry, const float LocalMouseX)
{
	const float SliderWidth = MyGeometry.GetLocalSize().X;
	if (SliderWidth <= 0.f) return; // Prevent division by zero

	const float NormalizedValue = FMath::Clamp(LocalMouseX / SliderWidth, 0.0f, 1.0f);

	const float NewValue = FMath::Lerp(SliderMinValue.Get(), SliderMaxValue.Get(), NormalizedValue);
	SetValueInternal(ELimenSliderInput::MouseDrag, NewValue, true);
}

void SLimenSlider::SetValueInternal(const ELimenSliderInput InputType, const float Value, const bool bShouldBroadcast)
{
	const float Min = SliderMinValue.Get();
	const float Max = SliderMaxValue.Get();
	
	CurrentSliderValue = FMath::Clamp(Value, Min, Max);

	if (SliderImage.IsValid())
	{
		const float FillPercent = (CurrentSliderValue - Min) / (Max - Min);
		SliderImage->SetRenderTransform(FSlateRenderTransform(FScale2D(FillPercent, 1.0f)));
	}

	if (SliderTextDisplay.IsValid())
	{
		SliderTextDisplay->SetText(GetValueAsText());
	}

	ValueChanged(LastInputType, GetValue());
	if (bShouldBroadcast)
	{
		check(InputType != ELimenSliderInput::Undefined)
		LastInputType = InputType;
		
		if (!BroadcastValueSetTimerHandle.IsValid())
		{
			using FDelegate = FWidgetActiveTimerDelegate;
			BroadcastValueSetTimerHandle = RegisterActiveTimer(0.f, FDelegate::CreateSP(this, &SLimenSlider::SafeBroadcastValueSet));
		}
	}
}

EActiveTimerReturnType SLimenSlider::SetBlink(double InCurrentTime, float InDeltaTime)
{
	if (bIsBlinkColorActive)
	{
		SetColorBasedOnValue(GetValue());
	}
	else
	{
		if (SliderImage.IsValid()) SliderImage->SetColorAndOpacity(BlinkColor);
		if (SliderBackground.IsValid())
		{
			SliderBackground->SetColorAndOpacity(BlinkColor);
			SliderBackground->SetColorAndOpacity(BlinkColor);
		}
		if (SliderTextDisplay.IsValid()) SliderTextDisplay->SetColorAndOpacity(BlinkColor);
		if (SliderImageDisplay.IsValid()) SliderImageDisplay->SetColorAndOpacity(BlinkColor);
	}
	
	bIsBlinkColorActive = !bIsBlinkColorActive;
	OnBlinkStateChanged.ExecuteIfBound(bIsBlinkColorActive);
	
	return EActiveTimerReturnType::Continue;
}

void SLimenSlider::SetColorBasedOnValue(const float Value)
{
	for (const auto& [Color, Range] : ValueColors.Get())
	{
		if (!Range.Contains(Value)) continue;

		if (SliderImage.IsValid()) SliderImage->SetColorAndOpacity(Color);
		if (SliderBackground.IsValid())
		{
			SliderBackground->SetColorAndOpacity(Color);
			SliderBackground->SetColorAndOpacity(Color);
		}
		if (SliderTextDisplay.IsValid()) SliderTextDisplay->SetColorAndOpacity(Color);
		if (SliderImageDisplay.IsValid()) SliderImageDisplay->SetColorAndOpacity(Color);

		break;
	}
}

float SLimenSlider::GetSliderKeyInputTickTime()
{
	const float StartInterval = StartingKeyInputInterval.Get();
	const float MinInterval = MinKeyInputInterval.Get();
	const float DecayRate = SliderKeyInputTimerExponent.Get();
	return MinInterval + (StartInterval - MinInterval) * FMath::Exp(-DecayRate * InputTimerTickCount);
}

EActiveTimerReturnType SLimenSlider::TickChangeSliderValue(double InCurrentTime, float InDeltaTime)
{
	if (ValueChangeMultiplier == 0)
	{
		InputTimerTickCount = 0;
		check(InputTimerHandle.IsValid())
		UnRegisterActiveTimer(InputTimerHandle.ToSharedRef());
		InputTimerHandle.Reset();
		
		LimenLog(TEXT("SLimenSlider"), FString::Printf(TEXT("Stopping Tick")));
		return EActiveTimerReturnType::Stop;
	}
	
	const float NewValue = CurrentSliderValue + (GetStepSize() * static_cast<float>(ValueChangeMultiplier));
	SetValueInternal(ELimenSliderInput::MouseDrag, NewValue, true);
	
	InputTimerTickCount++;
	
	LimenLog(TEXT("SLimenSlider"), FString::Printf(TEXT("Tick")));
	
	const float NextTime = GetSliderKeyInputTickTime();
	
	using FDelegate = FWidgetActiveTimerDelegate;
	const FDelegate Delegate = FDelegate::CreateSP(this, &SLimenSlider::TickChangeSliderValue);
	InputTimerHandle = RegisterActiveTimer(NextTime, Delegate);
	
	return EActiveTimerReturnType::Stop;
}

EActiveTimerReturnType SLimenSlider::SafeBroadcastValueSet(double InCurrentTime, float InDeltaTime)
{
	BroadcastValueSetTimerHandle.Reset();
	OnNewValueSet.ExecuteIfBound(CurrentSliderValue, LastInputType);
	return EActiveTimerReturnType::Stop;
}

END_SLATE_FUNCTION_BUILD_OPTIMIZATION
