// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "LimenTextLabel.generated.h"

class SHorizontalBox;

/** Displays a title and text value with independently configurable styling. */
UCLASS()
class LIMENWIDGETS_API ULimenTextLabel : public UWidget
{
	GENERATED_BODY()
	
public:
	/** Creates the title-and-value label with default styling. */
	ULimenTextLabel();
	/** Sets the label title. */
	UFUNCTION(BlueprintCallable)
	virtual void SetLabelTitle(const FText& InTitle);
	/** Sets the title font. */
	UFUNCTION(BlueprintCallable)
	virtual void SetLabelTitleFont(const FSlateFontInfo& InTitleFont);
	/** Sets the title padding. */
	UFUNCTION(BlueprintCallable)
	virtual void SetLabelTitlePadding(const FMargin& InPadding);
	/** Sets the title text color. */
	UFUNCTION(BlueprintCallable)
	virtual void SetLabelTitleTextColor(const FSlateColor& InColor);

	/** Sets the label value text. */
	UFUNCTION(BlueprintCallable)
	virtual void SetLabelValue(const FText& InValue);
	/** Sets the value font. */
	UFUNCTION(BlueprintCallable)
	virtual void SetLabelValueFont(const FSlateFontInfo& InValueFont);
	/** Sets the value padding. */
	UFUNCTION(BlueprintCallable)
	virtual void SetLabelValuePadding(const FMargin& InPadding);
	/** Sets the value text color. */
	UFUNCTION(BlueprintCallable)
	virtual void SetLabelValueTextColor(const FSlateColor& InColor);
	
	/** Releases the underlying Slate text blocks. */
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	/** Text displayed as the label title. */
	UPROPERTY(EditAnywhere, Category="Label")
	FText LabelTitle;
	/** Font used for the title. */
	UPROPERTY(EditAnywhere, Category="Label")
	FSlateFontInfo LabelTitleFont;
	/** Padding around the title. */
	UPROPERTY(EditAnywhere, Category="Label")
	FMargin LabelTitlePadding;
	/** Color of the title text. */
	UPROPERTY(EditAnywhere, Category="Label")
	FSlateColor LabelTitleTextColor;
	/** Vertical alignment of the title. */
	UPROPERTY(EditAnywhere, Category="Label")
	TEnumAsByte<EVerticalAlignment> LabelTitleVerticalAlignment;
	/** Horizontal alignment of the title. */
	UPROPERTY(EditAnywhere, Category="Label")
	TEnumAsByte<EHorizontalAlignment> LabelTitleHorizontalAlignment;

	/** Text displayed as the label value. */
	UPROPERTY(EditAnywhere, Category="Label")
	FText LabelValue;
	/** Font used for the value. */
	UPROPERTY(EditAnywhere, Category="Label")
	FSlateFontInfo LabelValueFont;
	/** Padding around the value. */
	UPROPERTY(EditAnywhere, Category="Label")
	FMargin LabelValuePadding;
	/** Color of the value text. */
	UPROPERTY(EditAnywhere, Category="Label")
	FSlateColor LabelValueTextColor;
	/** Vertical alignment of the value. */
	UPROPERTY(EditAnywhere, Category="Label")
	TEnumAsByte<EVerticalAlignment> LabelValueVerticalAlignment;
	/** Horizontal alignment of the value. */
	UPROPERTY(EditAnywhere, Category="Label")
	TEnumAsByte<EHorizontalAlignment> LabelValueHorizontalAlignment;
	
	/** Builds the Slate layout containing the title and value text blocks. */
	virtual TSharedRef<SWidget> RebuildWidget() override;
	
private:
	/** Slate text block displaying the title. */
	TSharedPtr<STextBlock> TitleTextBlock;
	/** Slate text block displaying the value. */
	TSharedPtr<STextBlock> ValueTextBlock;
	/** Root box whose slots hold the title and value. */
	TSharedPtr<SHorizontalBox> RootBox;
};

/** Widget that pairs a text title with a user widget as its value. */
UCLASS()
class LIMENWIDGETS_API ULimenLabel : public UWidget
{
	GENERATED_BODY()
	
public:
	/** Creates a label whose value is a child user widget. */
	ULimenLabel();
	
	/** Sets the label title. */
	virtual void SetLabelTitle(const FText& InTitle);
	/** Sets the title font. */
	virtual void SetLabelTitleFont(const FSlateFontInfo& InTitleFont);
	/** Sets the title padding. */
	virtual void SetLabelTitlePadding(const FMargin& InPadding);

	/** Sets the user widget used as this label's value. */
	virtual void SetLabelValue(UUserWidget* InWidget);
	/** Returns the instantiated value user widget, if available. */
	virtual UUserWidget* GetLabelValue() const;
	/** Returns the value widget cast to the requested user-widget class. */
	UFUNCTION(BlueprintCallable, meta=(DeterminesOutputType="Class"))
	UUserWidget* GetLabelValue(TSubclassOf<UUserWidget> Class) const;
	/** Returns the value widget cast to the requested user-widget type. */
	template<typename T>
	T* GetLabelValue() const
	{
		static_assert(TIsDerivedFrom<T, UUserWidget>::Value, "T must be derived from UUserWidget");
		return Cast<T>(GetLabelValue());
	}
	
	
	/** Releases the Slate resources owned by this label. */
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	/** Text displayed as the label title. */
	UPROPERTY(EditAnywhere, Category="Label")
	FText LabelTitle;
	/** Font used for the title. */
	UPROPERTY(EditAnywhere, Category="Label")
	FSlateFontInfo LabelTitleFont;
	/** Padding around the title. */
	UPROPERTY(EditAnywhere, Category="Label")
	FMargin LabelTitlePadding;
	/** Vertical alignment of the title. */
	UPROPERTY(EditAnywhere, Category="Label")
	TEnumAsByte<EVerticalAlignment> LabelTitleVerticalAlignment;
	/** Horizontal alignment of the title. */
	UPROPERTY(EditAnywhere, Category="Label")
	TEnumAsByte<EHorizontalAlignment> LabelTitleHorizontalAlignment;

	/** Class used to create the label's value widget. */
	UPROPERTY(EditAnywhere, Category="Label")
	TSubclassOf<UUserWidget> LabelValue;
	/** Padding around the value widget. */
	UPROPERTY(EditAnywhere, Category="Label")
	FMargin LabelValuePadding;
	/** Vertical alignment of the value widget. */
	UPROPERTY(EditAnywhere, Category="Label")
	TEnumAsByte<EVerticalAlignment> LabelValueVerticalAlignment;
	/** Horizontal alignment of the value widget. */
	UPROPERTY(EditAnywhere, Category="Label")
	TEnumAsByte<EHorizontalAlignment> LabelValueHorizontalAlignment;
	
	/** Builds the Slate layout containing the title and value widget. */
	virtual TSharedRef<SWidget> RebuildWidget() override;
	
private:
	/** Instantiated widget displayed as the label value. */
	TStrongObjectPtr<UUserWidget> LabelValueWidget;
	/** Slate text block displaying the title. */
	TSharedPtr<STextBlock> TitleTextBlock;
	/** Root box whose slots hold the title and value. */
	TSharedPtr<SHorizontalBox> RootBox;
};
