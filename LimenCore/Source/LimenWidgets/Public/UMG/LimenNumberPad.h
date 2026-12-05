// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "UMG/Buttons/LimenButton.h"
#include "LimenNumberPad.generated.h"


class ULimenButton;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLimenNumberPadCodeSubmited, bool, bIsCodeCorrect);

/**
 * 
 */
UCLASS()
class LIMENWIDGETS_API ULimenNumberPad : public UWidget
{
	GENERATED_BODY()

public:
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

	UPROPERTY(BlueprintAssignable)
	FLimenNumberPadCodeSubmited OnCodeSubmitted;

	UFUNCTION(BlueprintCallable)
	void ClearScreen();

protected:
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FText SubmitButtonText;
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FText ClearButtonText;
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FString Solution;
	UPROPERTY(EditAnywhere, Category="Number Pad")
	int32 MaxDigits;
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FSlateBrush ScreenBrush;
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FButtonStyle ButtonStyle;
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FSlateFontInfo ButtonFont;
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FSlateFontInfo ScreenFont;
	UPROPERTY(EditAnywhere, Category="Number Pad")
	FMargin ButtonPadding;

	virtual TSharedRef<SWidget> RebuildWidget() override;

	UFUNCTION()
	virtual void NumberPressed(ULimenButton* Button);
	UFUNCTION()
	virtual void ClearPressed(ULimenButton* Button);
	UFUNCTION()
	virtual void SubmitPressed(ULimenButton* Button);

private:
	TSharedPtr<STextBlock> Screen;

	TArray<TStrongObjectPtr<ULimenButton>> NumberButtons;
	TStrongObjectPtr<ULimenButton> SubmitButton;
	TStrongObjectPtr<ULimenButton> ClearButton;
};
