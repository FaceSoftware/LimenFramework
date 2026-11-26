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

UENUM(BlueprintType)
enum class ELimenSliderOrientation : uint8
{
	Horizontal = static_cast<uint8>(SLimenSlider::EOrientation::Horizontal),
	Vertical = static_cast<uint8>(SLimenSlider::EOrientation::Vertical),
};

UENUM(BlueprintType)
enum class ELimenSliderInput : uint8
{
	Undefined = static_cast<uint8>(SLimenSlider::ELimenSliderInput::Undefined),
	Code = static_cast<uint8>(SLimenSlider::ELimenSliderInput::Code),
	Typed = static_cast<uint8>(SLimenSlider::ELimenSliderInput::Typed),
	MouseDrag = static_cast<uint8>(SLimenSlider::ELimenSliderInput::MouseDrag),
};

UENUM(BlueprintType)
enum class ELimenSliderInputMethod : uint8
{
	Drag = static_cast<uint8>(SLimenSlider::ELimenSliderInputMethod::Drag),
	MousePosition = static_cast<uint8>(SLimenSlider::ELimenSliderInputMethod::MousePosition),
};

UENUM(BlueprintType)
enum class ELimenSliderDisplay : uint8
{
	None = static_cast<uint8>(SLimenSlider::ELimenSliderDisplay::None),
	Value = static_cast<uint8>(SLimenSlider::ELimenSliderDisplay::Value),
	CustomImage = static_cast<uint8>(SLimenSlider::ELimenSliderDisplay::CustomImage),
};


USTRUCT(BlueprintType)
struct LIMENWIDGETS_API FValueColor
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	FSlateColor Color;
	UPROPERTY(EditAnywhere)
	FFloatRange ValueRange;
	
	FValueColor() = default;
	explicit FValueColor(const SLimenSlider::FValueColor& RawStruct)
	{
		Color = RawStruct.Color;
		ValueRange = RawStruct.ValueRange;
	}
	
	FValueColor& operator=(const SLimenSlider::FValueColor& RawStruct)
	{
		Color = RawStruct.Color;
		ValueRange = RawStruct.ValueRange;
		return *this;
	}
	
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


/**
 * 
 */
UCLASS()
class LIMENWIDGETS_API ULimenSlider : public UWidget
{
	GENERATED_BODY()

public:
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLimenSliderEvent, ELimenSliderInput, InputType, float, NewValue);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLimenSliderBlinkEvent, const bool, bBlink);
	
	UPROPERTY(BlueprintAssignable)
	FLimenSliderEvent OnNewValueSet;
	UPROPERTY(BlueprintAssignable)
	FLimenSliderBlinkEvent OnBlink;
	
	ULimenSlider();
	virtual void ReleaseSlateResources(const bool bReleaseChildren) override;

	UFUNCTION(BlueprintCallable)
	float GetValue() const;
	UFUNCTION(BlueprintCallable)
	void SetValue(const float NewValue);
	UFUNCTION(BlueprintCallable)
	void SetValueRange(const FFloatRange& NewRange);
	UFUNCTION(BlueprintCallable)
	void SetDecimalDigitsCount(const int32 NewDecimalDigits);
	UFUNCTION(BlueprintCallable)
	int32 GetDecimalDigitsCount() const;
	UFUNCTION(BlueprintCallable)
	void SetBlinkState(const bool bNewState);
	UFUNCTION(BlueprintCallable)
	void SetBlinkColor(const FSlateColor InColor);
	UFUNCTION(BlueprintCallable)
	bool IsBlinking() const;
	UFUNCTION(BlueprintCallable)
	void SetUserCanEditValue(bool bCanEdit);
	UFUNCTION(BlueprintCallable)
	bool UserCanEditValue() const;
	UFUNCTION(BlueprintCallable)
	virtual float GetStepSize() const;
	UFUNCTION(BlueprintCallable)
	void SetSmoothInterpSliderToValue(bool bValue);
	UFUNCTION(BlueprintCallable)
	bool SmoothInterpSliderToValue() const;

protected:
	/**
	 * @brief Whether the input value should be clamped to the number of displayed decimals.
	 */
	UPROPERTY(EditAnywhere, Category="Input", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value"))
	bool bClampValueToDecimals;
	UPROPERTY(EditAnywhere, Category="Input")
	bool bCanReceiveFocus;
	UPROPERTY(EditAnywhere, Category="Input")
	ELimenSliderInputMethod SliderInputMethod;
	UPROPERTY(EditAnywhere, Category="Input")
	float InitialSliderValue;
	UPROPERTY(EditAnywhere, Category="Input")
	int32 DecimalDigits;
	UPROPERTY(EditAnywhere, Category="Input")
	float SliderMinValue;
	UPROPERTY(EditAnywhere, Category="Input")
	float SliderMaxValue;
	UPROPERTY(EditAnywhere, Category="Input")
	bool bUserCanEditValue;
	UPROPERTY(EditAnywhere, Category="Input", meta=(ClampMin=0))
	float SliderKeyInputTimerExponent;
	UPROPERTY(EditAnywhere, Category="Input", meta=(ClampMin=0))
	float StartingKeyInputInterval;
	UPROPERTY(EditAnywhere, Category="Input", meta=(ClampMin=0))
	float MinKeyInputInterval;
	
	UPROPERTY(EditAnywhere, Category="Blinking")
	FSlateColor BlinkColor;
	UPROPERTY(EditAnywhere, Category="Blinking", meta=(ClampMin="0"))
	float BlinkSpeed;
	
	UPROPERTY(EditAnywhere, Category="Display")
	ELimenSliderOrientation SliderOrientation;
	UPROPERTY(EditAnywhere, Category="Display")
	bool bInvertFillDirection;
	
	/**
	 * @brief Whether the slider should smoothly interpolate the fill between value changes.
	 * @warning Disabling usage when bUserCanEditValue is set, due to the fact that it does not play well with user input.
	 */
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="!bUserCanEditValue"))
	bool bSmoothInterpSliderToValue;
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="bSmoothInterpSliderToValue"))
	float InterpSpeed;
	
	UPROPERTY(EditAnywhere, Category="Display")
	FSlateBrush BackgroundBrush;
	UPROPERTY(EditAnywhere, Category="Display")
	FSlateBrush SliderBackgroundBrush;
	UPROPERTY(EditAnywhere, Category="Display")
	FSlateBrush SliderBackgroundHoveredBrush;
	UPROPERTY(EditAnywhere, Category="Display")
	FSlateBrush SliderBackgroundPressedBrush;

	UPROPERTY(EditAnywhere, Category="Display")
	FSlateBrush BorderBrush;
	UPROPERTY(EditAnywhere, Category="Display")
	FMargin BorderPadding;
	
	UPROPERTY(EditAnywhere, Category="Display")
	FSlateBrush SliderBrush;
	UPROPERTY(EditAnywhere, Category="Display")
	FMargin SliderPadding;
	
	UPROPERTY(EditAnywhere, Category="Display")
	ELimenSliderDisplay SliderDisplayMethod;
	UPROPERTY(EditAnywhere, Category="Display")
	TArray<FValueColor> ValueColors;
	UPROPERTY(EditAnywhere, Category="Display")
	float DisplayBoxWidth;
	
	UPROPERTY(EditAnywhere, Category="Display")
	TEnumAsByte<EHorizontalAlignment> DisplayHorizontalAlignment;
	UPROPERTY(EditAnywhere, Category="Display")
	TEnumAsByte<EVerticalAlignment> DisplayVerticalAlignment;
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::CustomImage"))
	FSlateBrush CustomImageBrush;
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value"))
	FSlateColor TextColor;
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value"))
	FSlateColor InvalidTextColor;
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value"))
	FSlateFontInfo NumberTextFont;
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value"))
	TEnumAsByte<ETextJustify::Type> NumberTextJustification;
	UPROPERTY(EditAnywhere, Category="Display", meta=(EditCondition="SliderDisplayMethod == ELimenSliderDisplay::Value"))
	FMargin NumberTextMargin;
	
	virtual TSharedRef<SWidget> RebuildWidget() override;
	
	virtual void NewValueSet(float Value, SLimenSlider::ELimenSliderInput Input);
	virtual void BlinkStateChanged(bool bIsBlinking);

private:
	TSharedPtr<SLimenSlider> Slider;
};
