// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/Text/TextLayout.h"
#include "Widgets/SCompoundWidget.h"


class SHorizontalBox;
class SVerticalBox;
class SMouseDetector;
class SPanel;
class SImage;
class SEditableText;


/**
 * 
 */
class LIMENWIDGETS_API SLimenSlider : public SCompoundWidget
{
public:
	enum class EOrientation : uint8
	{
		Horizontal,
		Vertical,
	};
	
	enum class ELimenSliderInput : uint8
	{
		Undefined = 0,
		Code = 0,
		Typed,
		MouseDrag,
	};

	enum class ELimenSliderInputMethod : uint8
	{
		Drag,
		MousePosition,
	};

	enum class ELimenSliderDisplay : uint8
	{
		None,
		Value,
		CustomImage,
	};


	struct FValueColor
	{
		FSlateColor Color;
		FFloatRange ValueRange;
	};
	
	DECLARE_DELEGATE_TwoParams(FNewValueSet, float, ELimenSliderInput)
	DECLARE_DELEGATE_OneParam(FBlinkEvent, bool)
	
	SLimenSlider();
	
	SLATE_BEGIN_ARGS(SLimenSlider)
		{
		}

		SLATE_EVENT(FNewValueSet, OnNewValueSet)
		SLATE_EVENT(FBlinkEvent, OnBlinkStateChanged)
		
		SLATE_ARGUMENT(bool, bCanReceiveFocus)
		SLATE_ARGUMENT(ELimenSliderDisplay, SliderDisplayMethod)
		SLATE_ARGUMENT(EOrientation, SliderOrientation)
		SLATE_ARGUMENT(bool, bInvertFillDirection)
		SLATE_ARGUMENT(bool, bSmoothInterpSliderToValue)
		SLATE_ARGUMENT(float, InterpSpeed)
		SLATE_ARGUMENT(bool, bUserCanEditValue)
		SLATE_ARGUMENT(float, InitialSliderValue)
		SLATE_ARGUMENT(bool, bClampValueToDecimals)

		SLATE_ATTRIBUTE(ELimenSliderInputMethod, SliderInputMethod)
		SLATE_ATTRIBUTE(int32, DecimalDigits)
		SLATE_ATTRIBUTE(float, SliderMinValue)
		SLATE_ATTRIBUTE(float, SliderMaxValue)
		SLATE_ATTRIBUTE(const FSlateBrush*, BackgroundBrush)
		SLATE_ATTRIBUTE(const FSlateBrush*, SliderBackgroundBrush)
		SLATE_ATTRIBUTE(const FSlateBrush*, SliderBackgroundHoveredBrush)
		SLATE_ATTRIBUTE(const FSlateBrush*, SliderBackgroundPressedBrush)
		SLATE_ATTRIBUTE(const FSlateBrush*, BorderBrush)
		SLATE_ATTRIBUTE(FMargin, BorderPadding)
		SLATE_ATTRIBUTE(const FSlateBrush*, SliderBrush)
		SLATE_ATTRIBUTE(FMargin, SliderPadding)
		SLATE_ATTRIBUTE(FSlateColor, BlinkColor)
		SLATE_ATTRIBUTE(float, BlinkSpeed)
		SLATE_ATTRIBUTE(TArray<FValueColor>, ValueColors)
		SLATE_ATTRIBUTE(float, DisplayBoxWidth)
		SLATE_ATTRIBUTE(TEnumAsByte<EHorizontalAlignment>, DisplayHorizontalAlignment)
		SLATE_ATTRIBUTE(TEnumAsByte<EVerticalAlignment>, DisplayVerticalAlignment)
		SLATE_ATTRIBUTE(const FSlateBrush*, CustomImageBrush)
		SLATE_ATTRIBUTE(FSlateColor, TextColor)
		SLATE_ATTRIBUTE(FSlateColor, InvalidTextColor)
		SLATE_ATTRIBUTE(FSlateFontInfo, NumberTextFont)
		SLATE_ATTRIBUTE(TEnumAsByte<ETextJustify::Type>, NumberTextJustification)
		SLATE_ATTRIBUTE(FMargin, NumberTextMargin)
		SLATE_ATTRIBUTE(float, SliderKeyInputTimerExponent)
		SLATE_ATTRIBUTE(float, StartingKeyInputInterval)
		SLATE_ATTRIBUTE(float, MinKeyInputInterval)
		
	SLATE_END_ARGS()

	/** Constructs this widget with InArgs */
	void Construct(const FArguments& InArgs);
	
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	
	virtual bool SupportsKeyboardFocus() const override;
	
	float GetValue() const;
	void SetValue(const float NewValue);
	void SetValueRange(const FFloatRange& NewRange);
	void SetDecimalDigitsCount(const int32 NewDecimalDigits);
	int32 GetDecimalDigitsCount() const;
	void SetBlinkState(const bool bNewState);
	void SetBlinkColor(const FSlateColor& InColor);
	bool IsBlinking() const;
	void SetUserCanEditValue(bool bCanEdit);
	bool UserCanEditValue() const;
	virtual float GetStepSize() const;
	void SetSmoothInterpSliderToValue(bool bValue);
	bool SmoothInterpSliderToValue() const;
	
protected:
	virtual void OnHover(const FGeometry& InGeometry, const FPointerEvent& Event);
	virtual void OnUnHover(const FPointerEvent& Event);
	virtual FReply OnPressed(const FGeometry& InGeometry, const FPointerEvent& Event);
	virtual FReply OnReleased(const FGeometry& InGeometry, const FPointerEvent& Event);
	virtual FReply OnMoved(const FGeometry& InGeometry, const FPointerEvent& Event);

	virtual void TextValueChanged(const FText& InText);
	virtual void TextValueCommited(const FText& InText, const ETextCommit::Type CommitType);

	virtual void ValueChanged(ELimenSliderInput InputType, float NewValue);
	
private:
	FKey LastValidKeyInput;
	
	bool bIsFocusable;
	
	TSharedPtr<SImage> SliderImage;
	TSharedPtr<SImage> SliderBackground;
	TSharedPtr<SPanel> Root;

	float CurrentSanitizedSliderValue;
	float CurrentActualSliderValue;
	bool bIsDragging;
	bool bIsHovering;
	FVector2D LastMousePosition;

	EMouseCursor::Type PreviousMouseCursor;
	bool bShouldRevertCursorIcon;

	FDelegateHandle WorldTickDelegate;
	ELimenSliderInput LastInputType;

	TSharedPtr<SWidget> SliderDisplay;
	TSharedPtr<SEditableText> SliderTextDisplay;
	TSharedPtr<SImage> SliderImageDisplay;
	TSharedPtr<SMouseDetector> InputDetector;

	bool bIsBlinking;
	bool bIsBlinkColorActive;
	
#pragma region SlateArgsCache
	
	FNewValueSet OnNewValueSet;
	FBlinkEvent OnBlinkStateChanged;
	
	ELimenSliderDisplay SliderDisplayMethod;
	
	TAttribute<float> SliderMinValue;
	TAttribute<float> SliderMaxValue;
	TAttribute<int32> DecimalDigits;
	TAttribute<float> BlinkSpeed;
	TAttribute<FSlateColor> BlinkColor;
	TAttribute<bool> bUserCanEditValue;
	TAttribute<const FSlateBrush*> BackgroundBrush;
	TAttribute<const FSlateBrush*> SliderBackgroundBrush;
	TAttribute<const FSlateBrush*> SliderBackgroundHoveredBrush;
	TAttribute<const FSlateBrush*> SliderBackgroundPressedBrush;
	TAttribute<TArray<FValueColor>> ValueColors;
	TAttribute<FSlateColor> TextColor;
	TAttribute<FSlateColor> InvalidTextColor;
	TAttribute<ELimenSliderInputMethod> SliderInputMethod;
	TAttribute<float> SliderKeyInputTimerExponent;
	TAttribute<float> StartingKeyInputInterval;
	TAttribute<float> MinKeyInputInterval;
	
	EOrientation SliderOrientation;
	bool bInvertFillDirection;
	
	bool bSmoothInterpSliderToValue;
	float InterpSpeed;
	bool bClampValueToDecimals;
	
#pragma endregion
	
	TSharedPtr<FActiveTimerHandle> BlinkTimerHandle;
	TSharedPtr<FActiveTimerHandle> InputTimerHandle;
	TSharedPtr<FActiveTimerHandle> BroadcastValueSetTimerHandle;
	int32 InputTimerTickCount;
	
	int32 ValueChangeMultiplier;

	struct FSmoothInterpSliderValueData
	{
		float CurrentFillPercent;
	} InterpSliderData;

	bool ValidateTextInput(const FString& InputText) const;
	FText GetValueAsText() const;
	void UpdateSliderPositionWithDelta(const FGeometry& MyGeometry, const FVector2D& Delta);
	void UpdateSliderPositionWithCursorPosition(const FGeometry& MyGeometry, const FVector2D& LocalMouseCoords);
	void SetValueInternal(const ELimenSliderInput InputType, float Value, bool bShouldBroadcast, bool bForceUpdate = false);

	EActiveTimerReturnType SetBlink(double InCurrentTime, float InDeltaTime);
	void SetColorBasedOnValue(const float Value);
	
	float GetSliderKeyInputTickTime();
	EActiveTimerReturnType TickChangeSliderValue(double InCurrentTime, float InDeltaTime);
	
	EActiveTimerReturnType SafeBroadcastValueSet(double InCurrentTime, float InDeltaTime);
	
	EActiveTimerReturnType TickSmoothInterpSliderValue(double InCurrentTime, float InDeltaTime);
};
