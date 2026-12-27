// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Slate/SLimenSlider.h"
#include "LimenSlider.generated.h"


namespace ETextJustify
{
	enum Type : int;
}

/** Layout direction exposed by the UMG slider. */
UENUM(BlueprintType)
enum class ELimenSliderOrientation : uint8
{
	/** Lay out the slider horizontally. */
	Horizontal = static_cast<uint8>(SLimenSlider::EOrientation::Horizontal),
	/** Lay out the slider vertically. */
	Vertical = static_cast<uint8>(SLimenSlider::EOrientation::Vertical),
};

/** Origin of a slider value update. */
UENUM(BlueprintType)
enum class ELimenSliderInput : uint8
{
	/** Input origin is unspecified. */
	Undefined = static_cast<uint8>(SLimenSlider::ELimenSliderInput::Undefined),
	/** Value was set programmatically. */
	Code = static_cast<uint8>(SLimenSlider::ELimenSliderInput::Code),
	/** Value was entered as text. */
	Typed = static_cast<uint8>(SLimenSlider::ELimenSliderInput::Typed),
	/** Value was changed by pointer dragging. */
	MouseDrag = static_cast<uint8>(SLimenSlider::ELimenSliderInput::MouseDrag),
	/** Value was changed with keyboard or gamepad keys. */
	Keyboard = static_cast<uint8>(SLimenSlider::ELimenSliderInput::Keyboard),
};

/** Pointer interaction model used by the slider. */
UENUM(BlueprintType)
enum class ELimenSliderInputMethod : uint8
{
	/** Change the value by dragging the slider thumb. */
	Drag = static_cast<uint8>(SLimenSlider::ELimenSliderInputMethod::Drag),
	/** Set the value from the pointer's position on the track. */
	MousePosition = static_cast<uint8>(SLimenSlider::ELimenSliderInputMethod::MousePosition),
};

/** Kind of accompanying content displayed by the slider. */
UENUM(BlueprintType)
enum class ELimenSliderDisplay : uint8
{
	/** Show no accompanying content. */
	None = static_cast<uint8>(SLimenSlider::ELimenSliderDisplay::None),
	/** Show the numeric slider value. */
	Value = static_cast<uint8>(SLimenSlider::ELimenSliderDisplay::Value),
	/** Show a configured custom image. */
	CustomImage = static_cast<uint8>(SLimenSlider::ELimenSliderDisplay::CustomImage),
};


USTRUCT(BlueprintType)
struct LIMENWIDGETS_API FValueColor
{
	GENERATED_BODY()

	/** Color assigned to the configured value range. */
	UPROPERTY(EditAnywhere)
	FSlateColor Color;
	/** Inclusive value interval associated with the color. */
	UPROPERTY(EditAnywhere)
	FFloatRange ValueRange;
	
	/** Creates an empty value-color mapping. */
	FValueColor() = default;
	/** Copies a Slate value-color mapping into the UMG representation. */
	explicit FValueColor(const SLimenSlider::FValueColor& RawStruct)
	{
		Color = RawStruct.Color;
		ValueRange = RawStruct.ValueRange;
	}
	
	/** Copies a Slate value-color mapping into this structure. */
	FValueColor& operator=(const SLimenSlider::FValueColor& RawStruct)
	{
		Color = RawStruct.Color;
		ValueRange = RawStruct.ValueRange;
		return *this;
	}
	
	/** Converts Slate value-color entries to UMG entries. */
	static TArray<FValueColor> ConvertArray(const TArray<SLimenSlider::FValueColor>& List)
	{
		TArray<FValueColor> Out;
		Out.Reserve(List.Num());
		for (const auto& RawColor : List)
		{
			Out.Push(FValueColor(RawColor));
		}
		return Out;
	}
	
	/** Converts UMG value-color entries to Slate entries. */
	static TArray<SLimenSlider::FValueColor> ConvertArrayToRaw(const TArray<FValueColor>& List)
	{
		TArray<SLimenSlider::FValueColor> Out;
		Out.Reserve(List.Num());
		for (const auto& RawColor : List)
		{
			SLimenSlider::FValueColor Element;
			Element.Color = RawColor.Color;
			Element.ValueRange = RawColor.ValueRange;
			Out.Push(Element);
		}
		return Out;
	}
};


/** UMG wrapper exposing the configurable Limen Slate slider. */
UCLASS()
class LIMENWIDGETS_API ULimenSlider : public UWidget
{
	GENERATED_BODY()

public:
	/** Broadcast when a slider value changes. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLimenSliderEvent, ELimenSliderInput, InputType, float, NewValue);
	/** Broadcast when the blink state changes. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLimenSliderBlinkEvent, const bool, bBlink);
	
	/** Broadcast when the slider value changes. */
	UPROPERTY(BlueprintAssignable)
	FLimenSliderEvent OnNewValueSet;
	/** Broadcast when the slider blink state changes. */
	UPROPERTY(BlueprintAssignable)
	FLimenSliderBlinkEvent OnBlink;
	
	/** Creates the slider with default configuration. */
	ULimenSlider();
	/** Releases the underlying Slate slider resources. */
	virtual void ReleaseSlateResources(const bool bReleaseChildren) override;

	/** Returns the current slider value. */
	UFUNCTION(BlueprintCallable)
	float GetValue() const;
	/** Sets the slider value. */
	UFUNCTION(BlueprintCallable)
	void SetValue(const float NewValue);
	/** Sets the allowed slider value range. */
	UFUNCTION(BlueprintCallable)
	void SetValueRange(const FFloatRange& NewRange);
	/** Sets the number of decimal digits used for values. */
	UFUNCTION(BlueprintCallable)
	void SetDecimalDigitsCount(const int32 NewDecimalDigits);
	/** Returns the configured decimal precision. */
	UFUNCTION(BlueprintCallable)
	int32 GetDecimalDigitsCount() const;
	/** Enables or disables the blink effect. */
	UFUNCTION(BlueprintCallable)
	void SetBlinkState(const bool bNewState);
	/** Sets the blink effect color. */
	UFUNCTION(BlueprintCallable)
	void SetBlinkColor(const FSlateColor InColor);
	/** Returns whether the blink effect is active. */
	UFUNCTION(BlueprintCallable)
	bool IsBlinking() const;
	/** Enables or disables direct numeric editing. */
	UFUNCTION(BlueprintCallable)
	void SetUserCanEditValue(bool bCanEdit);
	/** Returns whether direct numeric editing is enabled. */
	UFUNCTION(BlueprintCallable)
	bool UserCanEditValue() const;
	/** Returns the value increment used for keyboard input. */
	UFUNCTION(BlueprintCallable)
	virtual float GetStepSize() const;
	/** Enables or disables smoothing between displayed and target values. */
	UFUNCTION(BlueprintCallable)
	void SetSmoothInterpSliderToValue(bool bValue);
	/** Returns whether value interpolation is enabled. */
	UFUNCTION(BlueprintCallable)
	bool SmoothInterpSliderToValue() const;

protected:
	/**
	 * @brief Whether the input value should be clamped to the number of displayed decimals.
	 */
	UPROPERTY(EditAnywhere, Category="Input", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value"))
	bool bClampValueToDecimals;
	/** Whether the slider can receive keyboard focus. */
	UPROPERTY(EditAnywhere, Category="Input")
	bool bCanReceiveFocus;
	/** Pointer interaction model used to change the value. */
	UPROPERTY(EditAnywhere, Category="Input")
	ELimenSliderInputMethod SliderInputMethod;
	/** Value assigned when the widget is constructed. */
	UPROPERTY(EditAnywhere, Category="Input")
	float InitialSliderValue;
	/** Number of decimal digits used for value formatting. */
	UPROPERTY(EditAnywhere, Category="Input")
	int32 DecimalDigits;
	/** Minimum allowed slider value. */
	UPROPERTY(EditAnywhere, Category="Input")
	float SliderMinValue;
	/** Maximum allowed slider value. */
	UPROPERTY(EditAnywhere, Category="Input")
	float SliderMaxValue;
	/** Whether users can directly edit the numeric value. */
	UPROPERTY(EditAnywhere, Category="Input")
	bool bUserCanEditValue;
	/** Exponent controlling keyboard repeat acceleration. */
	UPROPERTY(EditAnywhere, Category="Input", meta=(ClampMin=0))
	float SliderKeyInputTimerExponent;
	/** Initial interval between repeated keyboard inputs, in seconds. */
	UPROPERTY(EditAnywhere, Category="Input", meta=(ClampMin=0))
	float StartingKeyInputInterval;
	/** Minimum interval between repeated keyboard inputs, in seconds. */
	UPROPERTY(EditAnywhere, Category="Input", meta=(ClampMin=0))
	float MinKeyInputInterval;
	
	/** Color used by the blink effect. */
	UPROPERTY(EditAnywhere, Category="Blinking")
	FSlateColor BlinkColor;
	/** Blink effect frequency. */
	UPROPERTY(EditAnywhere, Category="Blinking", meta=(ClampMin="0"))
	float BlinkSpeed;
	
	/** Orientation of the slider layout. */
	UPROPERTY(EditAnywhere, Category="Display")
	ELimenSliderOrientation SliderOrientation;
	/** Whether the fill direction is reversed. */
	UPROPERTY(EditAnywhere, Category="Display")
	bool bInvertFillDirection;
	
	/**
	 * @brief Whether the slider should smoothly interpolate the fill between value changes.
	 * @warning Disabling usage when bUserCanEditValue is set, due to the fact that it does not play well with user input.
	 */
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="!bUserCanEditValue"))
	bool bSmoothInterpSliderToValue;
	/** Speed used to interpolate the displayed fill toward the current value. */
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="bSmoothInterpSliderToValue"))
	float InterpSpeed;
	
	/** Brush behind the slider control. */
	UPROPERTY(EditAnywhere, Category="Display")
	FSlateBrush BackgroundBrush;
	/** Brush for the slider track in its normal state. */
	UPROPERTY(EditAnywhere, Category="Display")
	FSlateBrush SliderBackgroundBrush;
	/** Brush for the slider track while hovered. */
	UPROPERTY(EditAnywhere, Category="Display")
	FSlateBrush SliderBackgroundHoveredBrush;
	/** Brush for the slider track while pressed. */
	UPROPERTY(EditAnywhere, Category="Display")
	FSlateBrush SliderBackgroundPressedBrush;

	/** Brush around the accompanying display. */
	UPROPERTY(EditAnywhere, Category="Display")
	FSlateBrush BorderBrush;
	/** Padding inside the display border. */
	UPROPERTY(EditAnywhere, Category="Display")
	FMargin BorderPadding;
	
	/** Brush used to draw the slider thumb or fill. */
	UPROPERTY(EditAnywhere, Category="Display")
	FSlateBrush SliderBrush;
	/** Padding around the slider control. */
	UPROPERTY(EditAnywhere, Category="Display")
	FMargin SliderPadding;
	
	/** Kind of accompanying content displayed by the slider. */
	UPROPERTY(EditAnywhere, Category="Display")
	ELimenSliderDisplay SliderDisplayMethod;
	/** Colors associated with slider value ranges. */
	UPROPERTY(EditAnywhere, Category="Display")
	TArray<FValueColor> ValueColors;
	/** Width of the accompanying display box. */
	UPROPERTY(EditAnywhere, Category="Display")
	float DisplayBoxWidth;
	
	/** Horizontal alignment of the accompanying display. */
	UPROPERTY(EditAnywhere, Category="Display")
	TEnumAsByte<EHorizontalAlignment> DisplayHorizontalAlignment;
	/** Vertical alignment of the accompanying display. */
	UPROPERTY(EditAnywhere, Category="Display")
	TEnumAsByte<EVerticalAlignment> DisplayVerticalAlignment;
	/** Brush used when the display mode is a custom image. */
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::CustomImage"))
	FSlateBrush CustomImageBrush;
	/** Color of valid numeric value text. */
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value"))
	FSlateColor TextColor;
	/** Color used for invalid numeric text. */
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value"))
	FSlateColor InvalidTextColor;
	/** Font used for numeric value text. */
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value"))
	FSlateFontInfo NumberTextFont;
	/** Justification of numeric value text. */
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value"))
	TEnumAsByte<ETextJustify::Type> NumberTextJustification;
	/** Padding around numeric value text. */
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value"))
	FMargin NumberTextMargin;
	
	/** Creates the Slate representation of this slider. */
	virtual TSharedRef<SWidget> RebuildWidget() override;
	
	/** Handles value changes emitted by the underlying Slate slider. */
	virtual void NewValueSet(float Value, SLimenSlider::ELimenSliderInput Input);
	/** Handles blink-state changes from the underlying Slate slider. */
	virtual void BlinkStateChanged(bool bIsBlinking);

private:
	/** Underlying Slate slider widget. */
	TSharedPtr<SLimenSlider> Slider;
};
