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

/** Reports a change to the widget's visible state. */
DECLARE_MULTICAST_DELEGATE_OneParam(FLimenWidgetVisibilityChanged, const bool /* bIsVisible */);
/** Blueprint callback invoked after a widget has been hidden. */
DECLARE_DYNAMIC_DELEGATE(FLimenBlueprintWidgetHidden);
/** Native callback invoked after a widget has been hidden. */
DECLARE_DELEGATE(FLimenWidgetHidden);
/** Native callback invoked after a widget has been shown. */
DECLARE_DELEGATE(FLimenWidgetShown);

/** Base user widget with visibility animation, lifecycle callbacks, and viewport ordering. */
UCLASS(Abstract, Blueprintable, BlueprintType)
class LIMENWIDGETS_API ULimenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Returns a valid widget instance, optionally creating one when the supplied instance is invalid. */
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
	/** Broadcast when the widget's visible state changes. */
	FLimenWidgetVisibilityChanged OnLimenVisibilityChanged;
	/** Broadcast when a visibility animation finishes. */
	FLimenWidgetVisibilityChanged OnLimenAnimationFinished;

	/** Initializes the widget and its default visibility behavior. */
	explicit ULimenWidget(const FObjectInitializer& ObjectInitializer);
	
	/** Shows the widget, optionally skipping its show animation. */
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	bool ShowWidget(bool bSkipAnimation = false);
	/** Shows the widget and invokes the delegate when it is shown. */
	void ShowWidget(const FLimenWidgetShown& OnWidgetShown);
	/** Returns the duration of the configured show animation. */
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	float GetShowAnimationDuration() const;
	/** Forces the widget to show, optionally skipping animation. */
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	bool ForceShowWidget(bool bSkipAnimation = false);
	/** Hides the widget, optionally skipping animation or forcing the transition. */
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	bool HideWidget(bool bSkipAnimation = false, bool bForce = false);
	/** Returns the duration of the configured hide animation. */
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	float GetHideAnimationDuration() const;
	/** Forces the widget to hide, optionally skipping animation. */
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	bool ForceHideWidget(bool bSkipAnimation = false);
	/** Hides the widget and invokes the Blueprint delegate when hidden. */
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	void HideWidgetWithCallback(FLimenBlueprintWidgetHidden OnWidgetHidden);
	/** Hides the widget and invokes the native delegate when hidden. */
	void HideWidget(const FLimenWidgetHidden& OnWidgetHidden, bool bForce = false);
	/** Hides the widget, then removes it from its parent once any running show or hide animation and the hide complete. */
	virtual void HideAndRemoveFromParent();
	
	/** Toggles between the widget's default visible and hidden states. */
	void ToggleWidgetVisibility();
	/** Returns whether the widget is currently showing. */
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	virtual bool IsShowing() const;
	/** Returns whether the widget is currently hiding. */
	UFUNCTION(BlueprintCallable, Category="Limen|Widgets")
	virtual bool IsHiding() const;
	/** Returns whether a visibility animation is in progress. */
	bool IsAnimating() const;

	/** Returns the widget's default visible state. */
	ESlateVisibility GetDefaultVisibleState() const;
	/** Returns the widget's default hidden state. */
	ESlateVisibility GetDefaultHiddenState() const;
	
	/** Stops the show animation and flushes its completion. */
	void StopShowAnimationWithFlush();
	/** Stops the hide animation and flushes its completion. */
	void StopHideAnimationWithFlush();
	/** Stops all visibility animations and flushes their completion. */
	void StopAllAnimationsWithFlush();

protected:
	/** Optional animation played when the widget is shown. */
	UPROPERTY(BlueprintReadOnly, Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> ShowAnimation;
	/** Optional animation played when the widget is hidden. */
	UPROPERTY(BlueprintReadOnly, Category="Animation", Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> HideAnimation;

	/** Slate visibility applied while this widget is shown. */
	UPROPERTY(EditAnywhere, Category="Animation")
	ESlateVisibility DefaultVisibleState;
	/** Slate visibility applied while this widget is hidden. */
	UPROPERTY(EditAnywhere, Category="Animation")
	ESlateVisibility DefaultHiddenState;
	
	/** Called after the widget is constructed. */
	virtual void NativeConstruct() override;
	/** Called before the widget is destructed. */
	virtual void NativeDestruct() override;
	
	/** Hook called when the widget becomes visible. */
	virtual void WidgetVisible();
	/** Hook called when the widget becomes hidden. */
	virtual void WidgetHidden();

	/**
	 * @brief Sets the widget ZOrder. Only call this in the constructor.
	 * @param NewLevel 
	 */
	void SetWidgetLevel(const int32 NewLevel);
	/** Returns this widget's viewport ordering level. */
	uint8 GetWidgetLevel() const;

	/** Sets the Slate visibility used when the widget is shown. */
	void SetDefaultVisibleState(const ESlateVisibility NewDefaultVisibleState);
	/** Sets the Slate visibility used when the widget is hidden. */
	void SetDefaultHiddenState(const ESlateVisibility NewDefaultHiddenState);

private:
	/** Whether a show or hide animation is currently running. */
	bool bIsAnimating;
	/** Whether a removal is waiting for the running animation to finish. */
	bool bRemoveAfterHide = false;
	/** Viewport Z-order used when adding this widget. */
	int32 WidgetLevel = 0;
	/** Handle for the active show animation. */
	FWidgetAnimationHandle ShowAnimationHandle;
	/** Handle for the active hide animation. */
	FWidgetAnimationHandle HideAnimationHandle;

	/**
	 * @brief Defines how this widget is added to the viewport.
	 * The default behavior is calling AddToViewport.
	 */
	virtual void ShowWidgetMethod();
	/** Defines how this widget is hidden; override to customize the behavior. */
	virtual void HideWidgetMethod();

	/** Makes all child widgets visible. */
	void ShowAllChildren();
	/** Hides all child widgets. */
	void HideAllChildren();

	/** Blueprint callback waiting for the hide animation to finish. */
	FLimenBlueprintWidgetHidden CurrentBlueprintDelegate;
	/** Native callback waiting for the hide animation to finish. */
	FLimenWidgetHidden CurrentHiddenDelegate;
	/** Native callback waiting for the show operation to finish. */
	FLimenWidgetShown CurrentShownDelegate;
	/** Handles completion of a widget visibility animation. */
	UFUNCTION()
	void WidgetAnimationEnd_Internal(const bool bVisible);
	/** Handles changes to the widget's visible state. */
	UFUNCTION()
	void WidgetVisibilityChanged_Internal(const bool bVisible);

	/** Removes or destroys the widget after its hide operation. */
	UFUNCTION()
	void DestroyWidgetInternal(const bool bIsHideAnimation = true);

	/** Handles completion of the show animation with its state. */
	void ShowAnimationFinished(FWidgetAnimationState& State);
	/** Completes the show animation and invokes any pending callback. */
	void ShowAnimationFinished();
	/** Handles completion of the hide animation with its state. */
	void HideAnimationFinished(FWidgetAnimationState& State);
	/** Completes the hide animation and invokes any pending callback. */
	void HideAnimationFinished();
};
