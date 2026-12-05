// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LimenWidget.generated.h"


/// Widget Levels
/// 0 to 9 - HUD
/// 10 to 19 - Menus
/// 20 to 39 - Popups
/// 40 to 49 - Loading Screens

DECLARE_MULTICAST_DELEGATE_OneParam(FLimenWidgetVisibilityChanged, const bool /* bIsVisible */);
DECLARE_DYNAMIC_DELEGATE(FLimenBlueprintWidgetHidden);
DECLARE_DELEGATE(FLimenWidgetHidden);
DECLARE_DELEGATE(FLimenWidgetShown);

UCLASS(Abstract, Blueprintable, BlueprintType)
class LIMENWIDGETS_API ULimenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	template<typename T>
	FORCEINLINE static T* IsWidgetValid(UUserWidget* TestWidget, APlayerController* PlayerController, const TSubclassOf<ULimenWidget> WidgetClass, const bool bCreateIfNot)
	{
		if (IsValid(TestWidget))
		{
			return Cast<T>(TestWidget);
		}
		
		if (!bCreateIfNot)
		{
			return nullptr;
		}

		auto* OutWidget = CreateWidget(PlayerController, WidgetClass);
		check(IsValid(OutWidget))

		return Cast<T>(OutWidget);
	}

public:
	FLimenWidgetVisibilityChanged OnLimenVisibilityChanged;
	FLimenWidgetVisibilityChanged OnLimenAnimationFinished;

	explicit ULimenWidget(const FObjectInitializer& ObjectInitializer);
	
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	bool ShowWidget(bool bSkipAnimation = false);
	void ShowWidget(const FLimenWidgetShown& OnWidgetShown);
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	float GetShowAnimationDuration() const;
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	bool ForceShowWidget(bool bSkipAnimation = false);
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	bool HideWidget(bool bSkipAnimation = false, bool bForce = false);
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	float GetHideAnimationDuration() const;
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	bool ForceHideWidget(bool bSkipAnimation = false);
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	void HideWidgetWithCallback(FLimenBlueprintWidgetHidden OnWidgetHidden);
	void HideWidget(const FLimenWidgetHidden& OnWidgetHidden, bool bForce = false);
	virtual void RemoveFromParent() override;
	virtual void InstantlyRemoveFromParent();
	
	void ToggleWidgetVisibility();
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	virtual bool IsShowing() const;
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	virtual bool IsHiding() const;
	bool IsAnimating() const;

	ESlateVisibility GetDefaultVisibleState() const;
	ESlateVisibility GetDefaultHiddenState() const;
	
	void StopShowAnimationWithFlush();
	void StopHideAnimationWithFlush();
	void StopAllAnimationsWithFlush();

protected:
	UPROPERTY(BlueprintReadOnly, Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> ShowAnimation;
	UPROPERTY(BlueprintReadOnly, Category="Animation", Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> HideAnimation;

	UPROPERTY(EditAnywhere, Category="Animation")
	ESlateVisibility DefaultVisibleState;
	UPROPERTY(EditAnywhere, Category="Animation")
	ESlateVisibility DefaultHiddenState;
	
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	
	virtual void WidgetVisible();
	virtual void WidgetHidden();

	/**
	 * @brief Sets the widget ZOrder. Only call this in the constructor.
	 * @param NewLevel 
	 */
	void SetWidgetLevel(const int32 NewLevel);
	uint8 GetWidgetLevel() const;

	void SetDefaultVisibleState(const ESlateVisibility NewDefaultVisibleState);
	void SetDefaultHiddenState(const ESlateVisibility NewDefaultHiddenState);

private:
	bool bIsAnimating;
	int32 WidgetLevel = 0;
	FWidgetAnimationHandle ShowAnimationHandle;
	FWidgetAnimationHandle HideAnimationHandle;

	/**
	 * @brief Defines how this widget is added to the viewport.
	 * The default behavior is calling AddToViewport.
	 */
	virtual void ShowWidgetMethod();
	virtual void HideWidgetMethod();

	void ShowAllChildren();
	void HideAllChildren();

	FLimenBlueprintWidgetHidden CurrentBlueprintDelegate;
	FLimenWidgetHidden CurrentHiddenDelegate;
	FLimenWidgetShown CurrentShownDelegate;
	UFUNCTION()
	void WidgetAnimationEnd_Internal(const bool bVisible);
	UFUNCTION()
	void WidgetVisibilityChanged_Internal(const bool bVisible);

	UFUNCTION()
	void DestroyWidgetInternal(const bool bIsHideAnimation = true);

	void ShowAnimationFinished(FWidgetAnimationState& State);
	void ShowAnimationFinished();
	void HideAnimationFinished(FWidgetAnimationState& State);
	void HideAnimationFinished();
};
