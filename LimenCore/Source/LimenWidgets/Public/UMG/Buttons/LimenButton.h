// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Framework/Text/TextLayout.h"
#include "LimenButton.generated.h"


class SImage;
class SLimenButton;
class SButton;
class STextBlock;

/** A UMG button with configurable text, icon, selection state, and Slate effects. */
UCLASS()
class LIMENWIDGETS_API ULimenButton : public UWidget
{
	GENERATED_BODY()

public:
	/** Delegate broadcasting the button that raised a button event. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FButtonDelegate, ULimenButton*, Button);
	/** Broadcast when the button is clicked. */
	UPROPERTY(BlueprintAssignable)
	FButtonDelegate OnButtonClickedEvent;
	/** Broadcast when the button is double-clicked. */
	UPROPERTY(BlueprintAssignable)
	FButtonDelegate OnButtonDoubleClickedEvent;
	/** Broadcast when the pointer enters the button. */
	UPROPERTY(BlueprintAssignable)
	FButtonDelegate OnButtonHoveredEvent;
	/** Broadcast when the pointer leaves the button. */
	UPROPERTY(BlueprintAssignable)
	FButtonDelegate OnButtonUnhoveredEvent;
	/** Broadcast when the button becomes selected. */
	UPROPERTY(BlueprintAssignable)
	FButtonDelegate OnButtonSelected;
	/** Broadcast when the button becomes unselected. */
	UPROPERTY(BlueprintAssignable)
	FButtonDelegate OnButtonUnselected;

	/** Creates a button with the widget's default configuration. */
	ULimenButton();
	/** Releases the underlying Slate button and its child resources. */
	virtual void ReleaseSlateResources(const bool bReleaseChildren) override;
	
	/** Sets whether the button can receive keyboard focus. */
	UFUNCTION(BlueprintCallable)
	virtual void SetIsFocusable(bool bInIsFocusable);
	/** Sets the displayed button text. */
	UFUNCTION(BlueprintCallable)
	virtual void SetButtonText(const FText& NewText);
	/** Replaces the button's Slate style. */
	UFUNCTION(BlueprintCallable)
	virtual void SetButtonStyle(const FButtonStyle& NewStyle);
	/** Replaces the normal-state brush in the button style. */
	UFUNCTION(BlueprintCallable)
	virtual void SetButtonNormalBrush(const FSlateBrush& NewBrush);
	/** Sets the font used for the button text. */
	UFUNCTION(BlueprintCallable)
	virtual void SetButtonFont(const FSlateFontInfo& NewFont);
	/** Returns the button's stable identifier. */
	UFUNCTION(BlueprintCallable)
	const FName& GetButtonId() const &;
	/** Returns the currently displayed button text. */
	UFUNCTION(BlueprintCallable)
	const FText& GetButtonText() const &;
	/** Updates the button's selected state. */
	UFUNCTION(BlueprintCallable)
	void SetButtonSelectedState(const bool bSelected);
	/** Returns whether the button is selected. */
	UFUNCTION(BlueprintCallable)
	bool IsButtonSelected() const;
	
protected:
	/** Slate style applied in the normal button state. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button")
	FButtonStyle ButtonStyle;
	/** Slate style applied while the button is selected. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button")
	FButtonStyle ButtonSelectedStyle;
	/** Whether the button can receive keyboard focus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button")
	bool bIsFocusable;
	/** Identifier returned by GetButtonId. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button")
	FName ButtonId;
	
	/** Whether to display an icon alongside the button text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Icon")
	bool bUseIcon;
	/** Whether the icon is visible only while hovered or selected. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Icon", meta=(EditCondition="bUseIcon"))
	bool bOnlyShowIconOnHoverOrSelected;
	/** Brush used to draw the button icon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Icon", meta=(EditCondition="bUseIcon"))
	FSlateBrush IconBrush;
	/** Padding around the button icon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Icon", meta=(EditCondition="bUseIcon"))
	FMargin IconMargin;
	
	/** Text displayed by the button. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Text")
	FText Text;
	/** Horizontal alignment of the button text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Text")
	TEnumAsByte<EHorizontalAlignment> TextHorizontalAlignment;
	/** Vertical alignment of the button text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Text")
	TEnumAsByte<EVerticalAlignment> TextVerticalAlignment;
	/** Font used to render the button text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Text")
	FSlateFontInfo Font;
	/** Color applied to the button text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Text")
	FSlateColor TextColor;
	/** Padding around the button text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Text")
	FMargin TextMargin;
	/** Justification of the button text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Text")
	TEnumAsByte<ETextJustify::Type> TextJustification;
	
	/** Whether to activate the material effect on pointer hover. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|VFX")
	bool bUseEffectOnHover;
	/** Whether to activate the material effect on click. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|VFX")
	bool bUseEffectOnClick;
	/** Material texture parameter used by the button effect. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|VFX", meta=(EditCondition="bUseEffectOnHover || bUseEffectOnClick"))
	FName TextureParameter;
	/** Material toggle parameter used by the button effect. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|VFX", meta=(EditCondition="bUseEffectOnHover || bUseEffectOnClick"))
	FName ToggleParameter;
	/** Material applied to the button effect. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|VFX", meta=(EditCondition="bUseEffectOnHover || bUseEffectOnClick"))
	TWeakObjectPtr<UMaterialInterface> EffectMaterial;
	/** Duration of the button material effect, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|VFX", meta=(EditCondition="bUseEffectOnHover || bUseEffectOnClick"))
	float EffectDurationSeconds;
	
	/** Creates the Slate representation of this button. */
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** Handles a Slate click and broadcasts the click event. */
	virtual FReply OnClicked();
	/** Handles a Slate double-click and broadcasts the event. */
	virtual FReply OnDoubleClicked();
	/** Handles pointer entry and broadcasts the hover event. */
	virtual void OnHovered();
	/** Handles pointer exit and broadcasts the unhover event. */
	virtual void OnUnhovered();
	
	
private:
	TSharedPtr<SLimenButton> Button;
};
