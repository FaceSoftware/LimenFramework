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

/**
 * 
 */
UCLASS()
class LIMENWIDGETS_API ULimenButton : public UWidget
{
	GENERATED_BODY()

public:
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FButtonDelegate, ULimenButton*, Button);
	
	UPROPERTY(BlueprintAssignable)
	FButtonDelegate OnButtonClickedEvent;
	UPROPERTY(BlueprintAssignable)
	FButtonDelegate OnButtonDoubleClickedEvent;
	UPROPERTY(BlueprintAssignable)
	FButtonDelegate OnButtonHoveredEvent;
	UPROPERTY(BlueprintAssignable)
	FButtonDelegate OnButtonUnhoveredEvent;
	UPROPERTY(BlueprintAssignable)
	FButtonDelegate OnButtonSelected;
	UPROPERTY(BlueprintAssignable)
	FButtonDelegate OnButtonUnselected;

	ULimenButton();
	virtual void ReleaseSlateResources(const bool bReleaseChildren) override;
	
	UFUNCTION(BlueprintCallable)
	virtual void SetIsFocusable(bool bInIsFocusable);
	UFUNCTION(BlueprintCallable)
	virtual void SetButtonText(const FText& NewText);
	UFUNCTION(BlueprintCallable)
	virtual void SetButtonStyle(const FButtonStyle& NewStyle);
	UFUNCTION(BlueprintCallable)
	virtual void SetButtonNormalBrush(const FSlateBrush& NewBrush);
	UFUNCTION(BlueprintCallable)
	virtual void SetButtonFont(const FSlateFontInfo& NewFont);
	UFUNCTION(BlueprintCallable)
	const FName& GetButtonId() const &;
	UFUNCTION(BlueprintCallable)
	const FText& GetButtonText() const &;
	UFUNCTION(BlueprintCallable)
	void SetButtonSelectedState(const bool bSelected);
	UFUNCTION(BlueprintCallable)
	bool IsButtonSelected() const;
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button")
	FButtonStyle ButtonStyle;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button")
	FButtonStyle ButtonSelectedStyle;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button")
	bool bIsFocusable;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button")
	FName ButtonId;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Icon")
	bool bUseIcon;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Icon", meta=(EditCondition="bUseIcon"))
	bool bOnlyShowIconOnHoverOrSelected;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Icon", meta=(EditCondition="bUseIcon"))
	FSlateBrush IconBrush;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Icon", meta=(EditCondition="bUseIcon"))
	FMargin IconMargin;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Text")
	FText Text;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Text")
	TEnumAsByte<EHorizontalAlignment> TextHorizontalAlignment;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Text")
	TEnumAsByte<EVerticalAlignment> TextVerticalAlignment;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Text")
	FSlateFontInfo Font;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Text")
	FSlateColor TextColor;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Text")
	FMargin TextMargin;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|Text")
	TEnumAsByte<ETextJustify::Type> TextJustification;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|VFX")
	bool bUseEffectOnHover;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|VFX")
	bool bUseEffectOnClick;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|VFX", meta=(EditCondition="bUseEffectOnHover || bUseEffectOnClick"))
	FName TextureParameter;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|VFX", meta=(EditCondition="bUseEffectOnHover || bUseEffectOnClick"))
	FName ToggleParameter;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|VFX", meta=(EditCondition="bUseEffectOnHover || bUseEffectOnClick"))
	TWeakObjectPtr<UMaterialInterface> EffectMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Button|VFX", meta=(EditCondition="bUseEffectOnHover || bUseEffectOnClick"))
	float EffectDurationSeconds;
	
	virtual TSharedRef<SWidget> RebuildWidget() override;

	virtual FReply OnClicked();
	virtual FReply OnDoubleClicked();
	virtual void OnHovered();
	virtual void OnUnhovered();
	
	
private:
	TSharedPtr<SLimenButton> Button;
};
