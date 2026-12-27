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


/** Slate slider with configurable orientation, numeric editing, and value feedback. */
class LIMENWIDGETS_API SLimenSlider : public SCompoundWidget
{
public:
	/** Direction in which the slider is laid out. */
	enum class EOrientation : uint8
	{
		/** Lay out the slider horizontally. */
		Horizontal,
		/** Lay out the slider vertically. */
		Vertical,
	};
	
	/** Origin of a reported value update. */
	enum class ELimenSliderInput : uint8
	{
		/** Input origin is unspecified. */
		Undefined = 0,
		/** Value was set programmatically. */
		Code = 1,
		/** Value was entered as text. */
		Typed = 2,
		/** Value was changed by pointer dragging. */
		MouseDrag = 3,
		/** Value was changed with keyboard or gamepad keys. */
		Keyboard = 4,
	};

	/** Pointer interaction model used to change the value. */
	enum class ELimenSliderInputMethod : uint8
	{
		/** Change the value by dragging the slider thumb. */
		Drag,
		/** Set the value from the pointer's position on the track. */
		MousePosition,
	};

	/** Content presented alongside the slider control. */
	enum class ELimenSliderDisplay : uint8
	{
		/** Show no accompanying content. */
		None,
		/** Show the numeric slider value. */
		Value,
		/** Show a configured custom image. */
		CustomImage,
	};


	/** Associates a display color with an inclusive slider value range. */
	struct FValueColor
	{
		/** Color used within the associated range. */
		FSlateColor Color;
		/** Values that use this color. */
		FFloatRange ValueRange;
	};
	
	/** Reports a new slider value and its input origin. */
	DECLARE_DELEGATE_TwoParams(FNewValueSet, float, ELimenSliderInput)
	/** Reports changes to the blinking state. */
	DECLARE_DELEGATE_OneParam(FBlinkEvent, bool)
	
	/** Creates an unconstructed slider. */
	SLimenSlider();
	
	SLATE_BEGIN_ARGS(SLimenSlider)
		{
		}

		/** Receives value changes and blink-state changes. */
		SLATE_EVENT(FNewValueSet, OnNewValueSet)
		/** Receives blinking-state changes. */
		SLATE_EVENT(FBlinkEvent, OnBlinkStateChanged)
		
		/** Controls focus, display, orientation, fill direction, and interpolation behavior. */
		SLATE_ARGUMENT(bool, bCanReceiveFocus)
		/** Selects the slider's accompanying display. */
		SLATE_ARGUMENT(ELimenSliderDisplay, SliderDisplayMethod)
		/** Sets horizontal or vertical layout. */
		SLATE_ARGUMENT(EOrientation, SliderOrientation)
		/** Reverses the direction in which the filled portion grows. */
		SLATE_ARGUMENT(bool, bInvertFillDirection)
		/** Enables interpolation of the displayed value. */
		SLATE_ARGUMENT(bool, bSmoothInterpSliderToValue)
		/** Controls the interpolation speed. */
		SLATE_ARGUMENT(float, InterpSpeed)
		/** Allows direct editing of the numeric value. */
		SLATE_ARGUMENT(bool, bUserCanEditValue)
		/** Sets the initial slider value. */
		SLATE_ARGUMENT(float, InitialSliderValue)
		/** Clamps the value to the configured decimal precision. */
		SLATE_ARGUMENT(bool, bClampValueToDecimals)

		/** Configures numeric limits, input handling, visual resources, and display formatting. */
		SLATE_ATTRIBUTE(ELimenSliderInputMethod, SliderInputMethod)
		/** Number of decimal digits used for value formatting. */
		SLATE_ATTRIBUTE(int32, DecimalDigits)
		/** Minimum allowed slider value. */
		SLATE_ATTRIBUTE(float, SliderMinValue)
		/** Maximum allowed slider value. */
		SLATE_ATTRIBUTE(float, SliderMaxValue)
		/** Brush behind the slider control. */
		SLATE_ATTRIBUTE(const FSlateBrush*, BackgroundBrush)
		/** Brush for the slider track. */
		SLATE_ATTRIBUTE(const FSlateBrush*, SliderBackgroundBrush)
		/** Track brush while hovered. */
		SLATE_ATTRIBUTE(const FSlateBrush*, SliderBackgroundHoveredBrush)
		/** Track brush while pressed. */
		SLATE_ATTRIBUTE(const FSlateBrush*, SliderBackgroundPressedBrush)
		/** Brush around the slider display. */
		SLATE_ATTRIBUTE(const FSlateBrush*, BorderBrush)
		/** Padding inside the display border. */
		SLATE_ATTRIBUTE(FMargin, BorderPadding)
		/** Brush used for the slider thumb or fill. */
		SLATE_ATTRIBUTE(const FSlateBrush*, SliderBrush)
		/** Padding around the slider control. */
		SLATE_ATTRIBUTE(FMargin, SliderPadding)
		/** Color used by the blink effect. */
		SLATE_ATTRIBUTE(FSlateColor, BlinkColor)
		/** Blink effect frequency. */
		SLATE_ATTRIBUTE(float, BlinkSpeed)
		/** Colors associated with value ranges. */
		SLATE_ATTRIBUTE(TArray<FValueColor>, ValueColors)
		/** Width of the accompanying display box. */
		SLATE_ATTRIBUTE(float, DisplayBoxWidth)
		/** Horizontal alignment of the accompanying display. */
		SLATE_ATTRIBUTE(TEnumAsByte<EHorizontalAlignment>, DisplayHorizontalAlignment)
		/** Vertical alignment of the accompanying display. */
		SLATE_ATTRIBUTE(TEnumAsByte<EVerticalAlignment>, DisplayVerticalAlignment)
		/** Optional brush for an image display. */
		SLATE_ATTRIBUTE(const FSlateBrush*, CustomImageBrush)
		/** Color of the numeric value text. */
		SLATE_ATTRIBUTE(FSlateColor, TextColor)
		/** Color used when entered text is invalid. */
		SLATE_ATTRIBUTE(FSlateColor, InvalidTextColor)
		/** Font used for numeric value text. */
		SLATE_ATTRIBUTE(FSlateFontInfo, NumberTextFont)
		/** Justification of numeric value text. */
		SLATE_ATTRIBUTE(TEnumAsByte<ETextJustify::Type>, NumberTextJustification)
		/** Padding around numeric value text. */
		SLATE_ATTRIBUTE(FMargin, NumberTextMargin)
		/** Exponent controlling keyboard repeat acceleration. */
		SLATE_ATTRIBUTE(float, SliderKeyInputTimerExponent)
		/** Initial keyboard repeat interval in seconds. */
		SLATE_ATTRIBUTE(float, StartingKeyInputInterval)
		/** Minimum keyboard repeat interval in seconds. */
		SLATE_ATTRIBUTE(float, MinKeyInputInterval)
		
	SLATE_END_ARGS()

	/** Constructs this widget with InArgs */
	void Construct(const FArguments& InArgs);
	
	/** Handles keyboard value adjustment. */
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	/** Handles keyboard key release and repeat-state updates. */
	virtual FReply OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	
	/** Reports whether the slider can receive keyboard focus. */
	virtual bool SupportsKeyboardFocus() const override;
	
	/** Returns the current slider value. */
	float GetValue() const;
	/** Sets the slider value. */
	void SetValue(const float NewValue);
	/** Sets the allowed slider range. */
	void SetValueRange(const FFloatRange& NewRange);
	/** Sets numeric precision for displayed or typed values. */
	void SetDecimalDigitsCount(const int32 NewDecimalDigits);
	/** Returns numeric precision. */
	int32 GetDecimalDigitsCount() const;
	/** Starts or stops the blink effect. */
	void SetBlinkState(const bool bNewState);
	/** Sets the blink effect color. */
	void SetBlinkColor(const FSlateColor& InColor);
	/** Returns whether the blink effect is active. */
	bool IsBlinking() const;
	/** Enables or disables direct numeric editing. */
	void SetUserCanEditValue(bool bCanEdit);
	/** Returns whether direct numeric editing is enabled. */
	bool UserCanEditValue() const;
	/** Returns the value increment used for keyboard input. */
	virtual float GetStepSize() const;
	/** Enables or disables smoothing between the displayed and target values. */
	void SetSmoothInterpSliderToValue(bool bValue);
	/** Returns whether value interpolation is in effect; editable sliders never interpolate. */
	bool SmoothInterpSliderToValue() const;
	
protected:
	/** Handles pointer entry, exit, press, release, and movement. */
	virtual void OnHover(const FGeometry& InGeometry, const FPointerEvent& Event);
	/** Handles pointer exit. */
	virtual void OnUnHover(const FPointerEvent& Event);
	/** Handles pointer press on the slider. */
	virtual FReply OnPressed(const FGeometry& InGeometry, const FPointerEvent& Event);
	/** Handles pointer release from the slider. */
	virtual FReply OnReleased(const FGeometry& InGeometry, const FPointerEvent& Event);
	/** Handles pointer movement over the slider. */
	virtual FReply OnMoved(const FGeometry& InGeometry, const FPointerEvent& Event);

	/** Validates and processes text edits and commits. */
	virtual void TextValueChanged(const FText& InText);
	/** Validates and processes a committed text edit. */
	virtual void TextValueCommited(const FText& InText, const ETextCommit::Type CommitType);

	/** Applies a value update originating from the specified input. */
	virtual void ValueChanged(ELimenSliderInput InputType, float NewValue);
	
private:
	/** Most recent valid keyboard input key. */
	FKey LastValidKeyInput;
	
	/** Whether keyboard focus is enabled. */
	bool bIsFocusable;
	
	/** Image displaying the slider fill/thumb. */
	TSharedPtr<SImage> SliderImage;
	/** Image displaying the slider track. */
	TSharedPtr<SImage> SliderBackground;
	/** Root panel containing slider elements. */
	TSharedPtr<SPanel> Root;

	/** Slider value rounded to the configured precision. */
	float CurrentSanitizedSliderValue;
	/** Current unrounded slider value. */
	float CurrentActualSliderValue;
	/** Whether the pointer is currently dragging the slider. */
	bool bIsDragging;
	/** Whether the pointer is currently over the slider. */
	bool bIsHovering;
	/** Last recorded pointer position. */
	FVector2D LastMousePosition;

	/** Cursor shape active before slider interaction. */
	EMouseCursor::Type PreviousMouseCursor;
	/** Whether interaction should restore the previous cursor. */
	bool bShouldRevertCursorIcon;

	/** Handle for the world tick delegate. */
	FDelegateHandle WorldTickDelegate;
	/** Origin of the most recent value update. */
	ELimenSliderInput LastInputType;

	/** Widget used for the selected display mode. */
	TSharedPtr<SWidget> SliderDisplay;
	/** Editable numeric value display. */
	TSharedPtr<SEditableText> SliderTextDisplay;
	/** Image-based value display. */
	TSharedPtr<SImage> SliderImageDisplay;
	/** Widget forwarding pointer input to the slider. */
	TSharedPtr<SMouseDetector> InputDetector;

	/** Whether the blink effect is running. */
	bool bIsBlinking;
	/** Whether the active blink phase uses its highlight color. */
	bool bIsBlinkColorActive;
	
#pragma region SlateArgsCache
	
	/** Callback invoked when the slider value changes. */
	FNewValueSet OnNewValueSet;
	/** Callback invoked when blink state changes. */
	FBlinkEvent OnBlinkStateChanged;
	
	/** Display mode cached from the construction arguments. */
	ELimenSliderDisplay SliderDisplayMethod;

	/** Cached minimum slider value attribute. */
	TAttribute<float> SliderMinValue;
	/** Cached maximum slider value attribute. */
	TAttribute<float> SliderMaxValue;
	/** Cached numeric precision attribute. */
	TAttribute<int32> DecimalDigits;
	/** Cached blink speed attribute. */
	TAttribute<float> BlinkSpeed;
	/** Cached blink color attribute. */
	TAttribute<FSlateColor> BlinkColor;
	/** Cached value-editing permission attribute. */
	TAttribute<bool> bUserCanEditValue;
	/** Cached overall background brush attribute. */
	TAttribute<const FSlateBrush*> BackgroundBrush;
	/** Cached normal slider track brush attribute. */
	TAttribute<const FSlateBrush*> SliderBackgroundBrush;
	/** Cached hovered slider track brush attribute. */
	TAttribute<const FSlateBrush*> SliderBackgroundHoveredBrush;
	/** Cached pressed slider track brush attribute. */
	TAttribute<const FSlateBrush*> SliderBackgroundPressedBrush;
	/** Cached value-range color attribute. */
	TAttribute<TArray<FValueColor>> ValueColors;
	/** Cached numeric text color attribute. */
	TAttribute<FSlateColor> TextColor;
	/** Cached invalid numeric text color attribute. */
	TAttribute<FSlateColor> InvalidTextColor;
	/** Cached pointer input method attribute. */
	TAttribute<ELimenSliderInputMethod> SliderInputMethod;
	/** Cached keyboard repeat acceleration exponent attribute. */
	TAttribute<float> SliderKeyInputTimerExponent;
	/** Cached initial keyboard repeat interval attribute. */
	TAttribute<float> StartingKeyInputInterval;
	/** Cached minimum keyboard repeat interval attribute. */
	TAttribute<float> MinKeyInputInterval;
	
	/** Layout orientation. */
	EOrientation SliderOrientation;
	/** Whether the fill direction is inverted. */
	bool bInvertFillDirection;
	
	/** Whether displayed value interpolation is enabled. */
	bool bSmoothInterpSliderToValue;
	/** Speed used for value interpolation. */
	float InterpSpeed;
	/** Whether values are clamped to configured decimal precision. */
	bool bClampValueToDecimals;
	
#pragma endregion
	
	/** Active timer for blink updates. */
	TSharedPtr<FActiveTimerHandle> BlinkTimerHandle;
	/** Active timer for repeated keyboard input. */
	TSharedPtr<FActiveTimerHandle> InputTimerHandle;
	/** Active timer for deferred value-change broadcasts. */
	TSharedPtr<FActiveTimerHandle> BroadcastValueSetTimerHandle;
	/** Active timer for fill interpolation. */
	TSharedPtr<FActiveTimerHandle> InterpTimerHandle;
	/** Number of keyboard repeat timer ticks elapsed. */
	int32 InputTimerTickCount;
	
	/** Multiplier applied to keyboard value steps. */
	int32 ValueChangeMultiplier;

	/** State used to interpolate the slider's visible fill. */
	struct FSmoothInterpSliderValueData
	{
		/** Current interpolated fill percentage. */
		float CurrentFillPercent;
	} InterpSliderData;

	/** Checks whether text is a valid slider value. */
	bool ValidateTextInput(const FString& InputText) const;
	/** Formats the current value for display. */
	FText GetValueAsText() const;
	/** Clamps a value to the range and, if configured, to the decimal precision. */
	float SanitizeValue(float Value) const;
	/** Returns the value's position within the range as a fill fraction. */
	float GetFillPercent(float Value) const;
	/** Returns the resize cursor matching the slider orientation. */
	EMouseCursor::Type GetResizeCursor() const;
	/** Updates the slider position from pointer movement. */
	void UpdateSliderPositionWithDelta(const FGeometry& MyGeometry, const FVector2D& Delta);
	/** Updates the slider position from a local pointer coordinate. */
	void UpdateSliderPositionWithCursorPosition(const FGeometry& MyGeometry, const FVector2D& LocalMouseCoords);
	/** Sets the value internally, optionally broadcasting and forcing an update. */
	void SetValueInternal(const ELimenSliderInput InputType, float Value, bool bShouldBroadcast, bool bForceUpdate = false);

	/** Advances the blink effect timer. */
	EActiveTimerReturnType SetBlink(double InCurrentTime, float InDeltaTime);
	/** Selects display colors for the supplied value. */
	void SetColorBasedOnValue(const float Value);
	
	/** Calculates the current repeat interval for keyboard input. */
	float GetSliderKeyInputTickTime();
	/** Advances repeated keyboard value changes. */
	EActiveTimerReturnType TickChangeSliderValue(double InCurrentTime, float InDeltaTime);
	
	/** Broadcasts a pending value change from a timer callback. */
	EActiveTimerReturnType SafeBroadcastValueSet(double InCurrentTime, float InDeltaTime);
	
	/** Advances interpolation of the displayed slider fill. */
	EActiveTimerReturnType TickSmoothInterpSliderValue(double InCurrentTime, float InDeltaTime);
};
