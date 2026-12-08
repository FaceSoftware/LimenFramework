// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "UMG/Buttons/LimenButton.h"
#include "LimenNumberPad.generated.h"


class ULimenButton;

/** Reports whether a submitted numeric code matches the configured solution. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLimenNumberPadCodeSubmited, bool, bIsCodeCorrect);

/** Widget presenting a numeric code-entry pad. */
UCLASS()
class LIMENWIDGETS_API ULimenNumberPad : public UWidget
{
	GENERATED_BODY()

public:
	/** Releases the Slate resources owned by this keypad. */
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

	/** Broadcast when a submitted code is checked. */
	UPROPERTY(BlueprintAssignable)
	FLimenNumberPadCodeSubmited OnCodeSubmitted;

	/** Clears the displayed code. */
	UFUNCTION(BlueprintCallable)
	void ClearScreen();

protected:
	/** Text displayed on the submit button. */
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FText SubmitButtonText;
	/** Text displayed on the clear button. */
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FText ClearButtonText;
	/** Code accepted by the keypad. */
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FString Solution;
	/** Maximum number of digits accepted. */
	UPROPERTY(EditAnywhere, Category="Number Pad")
	int32 MaxDigits;
	/** Brush used by the code display. */
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FSlateBrush ScreenBrush;
	/** Style applied to keypad buttons. */
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FButtonStyle ButtonStyle;
	/** Font used for button labels. */
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FSlateFontInfo ButtonFont;
	/** Font used for the displayed code. */
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FSlateFontInfo ScreenFont;
	/** Padding applied around button contents. */
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FMargin ButtonPadding;

	/** Builds the Slate keypad widget. */
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** Handles a numeric button press. */
	UFUNCTION()
	virtual void NumberPressed(ULimenButton* Button);
	/** Clears the entered code in response to the clear button. */
	UFUNCTION()
	virtual void ClearPressed(ULimenButton* Button);
	/** Validates and submits the entered code. */
	UFUNCTION()
	virtual void SubmitPressed(ULimenButton* Button);

private:
	/** Text block displaying the entered code. */
	TSharedPtr<STextBlock> Screen;

	/** Strong references to the digit buttons created for the keypad. */
	TArray<TStrongObjectPtr<ULimenButton>> NumberButtons;
	/** Strong reference to the submit button. */
	TStrongObjectPtr<ULimenButton> SubmitButton;
	/** Strong reference to the clear button. */
	TStrongObjectPtr<ULimenButton> ClearButton;
};
